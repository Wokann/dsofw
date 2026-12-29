#include "player_manager.h"
#include "sound_fade.h"
#include "sound_heap.h"

enum { PLAYER_COUNT = 16, GROUP_COUNT = 32 };
enum { IDLE, PLAYING, FADING };

struct PlayerGroup {
    struct LinkedList players, heaps;
    u32 limit;
};

struct PlayerHeap {
    struct ListNode link;
    struct SoundHeap *heap;
    struct SoundPlayer *owner;
    int group;
};

struct SoundPlayer {
    struct SoundHandle *handle;
    struct PlayerGroup *group;
    struct PlayerHeap *memory;
    struct ListNode groupLink, priorityLink;
    struct SoundFade fade;
    u8 state, started, flags;
    u32 startTag;
    u16 source, sequence, archive, index;
    u8 slot, priority;
    short volume;
    u8 sequenceVolume, playerVolume;
};

static struct LinkedList ActivePlayers, FreePlayers;
static struct PlayerGroup PlayerGroups[GROUP_COUNT];
static struct SoundPlayer Players[PLAYER_COUNT];

#define PLAYER_OFFSET(field) ((int)&((struct SoundPlayer *)0)->field)

/* Attenuation in tenths of a decibel. / 每级音量对应的衰减值，单位为 0.1 dB。 */
static const short VolumeAttenuation[128] = {
    -723, -421, -361, -325, -300, -281, -265, -252,
    -240, -230, -221, -212, -205, -198, -192, -186,
    -180, -175, -170, -165, -161, -156, -152, -148,
    -145, -141, -138, -134, -131, -128, -125, -122,
    -120, -117, -114, -112, -110, -107, -105, -103,
    -100,  -98,  -96,  -94,  -92,  -90,  -88,  -86,
     -85,  -83,  -81,  -79,  -78,  -76,  -74,  -73,
     -71,  -70,  -68,  -67,  -65,  -64,  -62,  -61,
     -60,  -58,  -57,  -56,  -54,  -53,  -52,  -51,
     -49,  -48,  -47,  -46,  -45,  -43,  -42,  -41,
     -40,  -39,  -38,  -37,  -36,  -35,  -34,  -33,
     -32,  -31,  -30,  -29,  -28,  -27,  -26,  -25,
     -24,  -23,  -23,  -22,  -21,  -20,  -19,  -18,
     -17,  -17,  -16,  -15,  -14,  -13,  -12,  -12,
     -11,  -10,   -9,   -9,   -8,   -7,   -6,   -6,
      -5,   -4,   -3,   -3,   -2,   -1,   -1,    0,
};

u32 ReadPlayerMask(void);
u32 GetRequestTag(void);
int IsRequestComplete(u32 tag);
void QueueStopSequence(u32 player);
void QueueStartSequence(u32 player, u32 sequence, u32 offset, u32 bank);
void QueuePlayerHalfword(u32 player, u32 value);
void QueuePlayerByte(u32 player, u32 value);
void QueueTrackHalfword(u32 player, u32 tracks, u32 value);
void QueueTrackByte(u32 player, u32 tracks, u32 value);

static void ChangePlayerPriority(struct SoundPlayer *player, int priority);
static void DisposePlayerHeap(void *data, u32 size, u32 arg1, u32 arg2);
static void RecyclePlayer(struct SoundPlayer *player);
static struct SoundPlayer *TakePlayer(int priority);
static void StopPlayerNow(struct SoundPlayer *player);
static void InsertActivePlayer(struct SoundPlayer *player);
static void InsertGroupPlayer(struct PlayerGroup *group, struct SoundPlayer *player);
static void ResetPlayerState(struct SoundPlayer *player);
static void StopSoundPlayer(struct SoundPlayer *player, int frames);
static void DetachSoundHandle(struct SoundHandle *handle);

void InitSoundPlayers(void)
{
    int i;

    InitLinkedList(&ActivePlayers, PLAYER_OFFSET(priorityLink));
    InitLinkedList(&FreePlayers, PLAYER_OFFSET(priorityLink));
    for (i = 0; i < PLAYER_COUNT; i++) {
        struct SoundPlayer *player = &Players[i];

        player->state = IDLE;
        player->slot = i;
        AppendListItem(&FreePlayers, player);
    }
    for (i = 0; i < GROUP_COUNT; i++) {
        struct PlayerGroup *group = &PlayerGroups[i];

        InitLinkedList(&group->players, PLAYER_OFFSET(groupLink));
        InitLinkedList(&group->heaps, 0);
        group->limit = 1;
    }
}

void UpdateSoundPlayers(void)
{
    struct SoundPlayer *player, *next;
    u32 mask = ReadPlayerMask();

    for (player = NextListItem(&ActivePlayers, 0); player; player = next) {
        int volume;

        next = NextListItem(&ActivePlayers, player);
        /* The ARM7 mask can lag behind a new start command.
         * ARM7 确认启动命令前，不能按播放掩码回收槽位。 */
        if (!player->started && IsRequestComplete(player->startTag))
            player->started = 1;
        if (player->started && !(mask & (1UL << player->slot))) {
            RecyclePlayer(player);
            continue;
        }
        AdvanceSoundFade(&player->fade);
        int group = VolumeAttenuation[player->playerVolume];
        int sequence = VolumeAttenuation[player->sequenceVolume];
        int fade = VolumeAttenuation[GetSoundFadeValue(&player->fade) >> 8];
        volume = fade + (sequence + group);
        if (volume < -723)
            volume = -723;
        else if (volume > 0)
            volume = 0;
        if (volume != player->volume) {
            QueuePlayerHalfword(player->slot, volume);
            player->volume = volume;
        }
        if (player->state == FADING && SoundFadeFinished(&player->fade))
            StopPlayerNow(player);
    }
}

void SetPlayerLimit(int player, int limit)
{
    PlayerGroups[player].limit = (u16)limit;
}

int CreatePlayerHeap(int player, struct SoundHeap *heap, u32 size)
{
    struct PlayerHeap *memory = AllocSoundMemory(heap, size + sizeof(*memory), DisposePlayerHeap, 0, 0);
    struct SoundHeap *subheap;

    if (!memory)
        return 0;
    memory->owner = 0;
    memory->group = player;
    memory->heap = 0;
    subheap = CreateSoundHeap(memory + 1, size);
    if (!subheap)
        return 0;
    memory->heap = subheap;
    AppendListItem(&PlayerGroups[player].heaps, memory);
    return 1;
}

void StopSequenceByHandle(struct SoundHandle *handle, int frames)
{
    StopSoundPlayer(handle->player, frames);
}

void ResetSequenceHandle(struct SoundHandle *handle)
{
    handle->player = 0;
}

static void DetachSoundHandle(struct SoundHandle *handle)
{
    if (handle->player) {
        handle->player->handle = 0;
        handle->player = 0;
    }
}

u16 GetPlayerUseCount(unsigned index)
{
    return PlayerGroups[index].players.count;
}

void SetSequenceVolume(struct SoundHandle *handle, int volume)
{
    if (handle->player)
        handle->player->sequenceVolume = volume;
}

void SetPlayerVolume(struct SoundHandle *handle, int volume, int frames)
{
    if (handle->player && handle->player->state != FADING)
        SetSoundFade(&handle->player->fade, volume << 8, frames);
}

void SetSequenceChannelPriority(struct SoundHandle *handle, int priority)
{
    if (handle->player)
        QueuePlayerByte(handle->player->slot, priority);
}

void SetTrackPitch(struct SoundHandle *handle, unsigned mask, int pitch)
{
    if (handle->player)
        QueueTrackHalfword(handle->player->slot, mask, pitch);
}

void SetTrackOption(struct SoundHandle *handle, unsigned mask, int value)
{
    if (handle->player)
        QueueTrackByte(handle->player->slot, mask, value);
}

void SetSequenceOrigin(struct SoundHandle *handle, int archive, int index)
{
    if (handle->player) {
        handle->player->source = 2;
        handle->player->archive = archive;
        handle->player->index = index;
    }
}

struct SoundPlayer *AcquireSoundPlayer(struct SoundHandle *handle, int player, int priority)
{
    struct PlayerGroup *group = &PlayerGroups[player];
    struct SoundPlayer *voice;

    if (handle->player)
        DetachSoundHandle(handle);
    /* Enforce the group limit before competing for a hardware player.
     * 先处理组内上限，再从全局队列取得播放槽。 */
    if (group->players.count >= group->limit) {
        voice = NextListItem(&group->players, 0);
        if (!voice)
            return 0;
        if (priority < voice->priority)
            return 0;
        StopPlayerNow(voice);
    }
    voice = TakePlayer(priority);
    if (!voice)
        return 0;
    InsertGroupPlayer(group, voice);
    voice->handle = handle;
    handle->player = voice;
    return voice;
}

void ReleaseSoundPlayer(struct SoundPlayer *player)
{
    RecyclePlayer(player);
}

void StartSoundPlayer(struct SoundPlayer *player, const void *data, u32 offset, struct SoundBank *bank)
{
    QueueStartSequence(player->slot, (u32)data, offset, (u32)bank);
    ResetPlayerState(player);
    player->startTag = GetRequestTag();
    player->state = PLAYING;
}

static void StopSoundPlayer(struct SoundPlayer *player, int frames)
{
    if (player && player->state != IDLE) {
        if (!frames) {
            StopPlayerNow(player);
            return;
        }
        SetSoundFade(&player->fade, 0, frames);
        ChangePlayerPriority(player, 0);
        player->state = FADING;
    }
}

static void ResetPlayerState(struct SoundPlayer *player)
{
    player->flags = 0;
    player->started = 0;
    player->source = 0;
    player->volume = 0;
    player->sequenceVolume = 127;
    player->playerVolume = 127;
    InitSoundFade(&player->fade);
    SetSoundFade(&player->fade, 127 << 8, 1);
}

static void InsertGroupPlayer(struct PlayerGroup *group, struct SoundPlayer *player)
{
    struct SoundPlayer *next;

    for (next = NextListItem(&group->players, 0); next; next = NextListItem(&group->players, next)) {
        if (player->priority < next->priority)
            break;
    }
    InsertListItem(&group->players, next, player);
    player->group = group;
}

static void InsertActivePlayer(struct SoundPlayer *player)
{
    struct SoundPlayer *next;

    for (next = NextListItem(&ActivePlayers, 0); next; next = NextListItem(&ActivePlayers, next)) {
        if (player->priority < next->priority)
            break;
    }
    InsertListItem(&ActivePlayers, next, player);
}

static void StopPlayerNow(struct SoundPlayer *player)
{
    QueueStopSequence(player->slot);
    RecyclePlayer(player);
}

static struct SoundPlayer *TakePlayer(int priority)
{
    struct SoundPlayer *player = NextListItem(&FreePlayers, 0);

    if (!player) {
        player = NextListItem(&ActivePlayers, 0);
        if (priority < player->priority)
            return 0;
        StopPlayerNow(player);
    }
    RemoveListItem(&FreePlayers, player);
    player->priority = priority;
    InsertActivePlayer(player);
    return player;
}

static void RecyclePlayer(struct SoundPlayer *player)
{
    struct PlayerGroup *group;

    if (player->handle) {
        player->handle->player = 0;
        player->handle = 0;
    }
    group = player->group;
    RemoveListItem(&group->players, player);
    player->group = 0;
    if (player->memory) {
        AppendListItem(&group->heaps, player->memory);
        player->memory->owner = 0;
        player->memory = 0;
    }
    RemoveListItem(&ActivePlayers, player);
    AppendListItem(&FreePlayers, player);
    player->state = IDLE;
}

static void DisposePlayerHeap(void *data, u32 size, u32 arg1, u32 arg2)
{
    struct PlayerHeap *memory = data;

    if (memory->heap) {
        DestroySoundHeap(memory->heap);
        if (memory->owner)
            memory->owner->memory = 0;
        else
            RemoveListItem(&PlayerGroups[memory->group].heaps, memory);
    }
}

static void ChangePlayerPriority(struct SoundPlayer *player, int priority)
{
    struct PlayerGroup *group = player->group;

    if (group) {
        RemoveListItem(&group->players, player);
        player->group = 0;
    }
    RemoveListItem(&ActivePlayers, player);
    player->priority = priority;
    if (group)
        InsertGroupPlayer(group, player);
    InsertActivePlayer(player);
}
