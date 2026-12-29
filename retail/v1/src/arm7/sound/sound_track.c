#include "sound_driver.h"

const short SoundVolumeTable[128] __attribute__((aligned(4))) = {
    -723, -722, -721, -651, -601, -562, -530, -503,
    -480, -460, -442, -425, -410, -396, -383, -371,
    -360, -349, -339, -330, -321, -313, -305, -297,
    -289, -282, -276, -269, -263, -257, -251, -245,
    -239, -234, -229, -224, -219, -214, -210, -205,
    -201, -196, -192, -188, -184, -180, -176, -173,
    -169, -165, -162, -158, -155, -152, -149, -145,
    -142, -139, -136, -133, -130, -127, -125, -122,
    -119, -116, -114, -111, -109, -106, -103, -101,
    -99, -96, -94, -91, -89, -87, -85, -82,
    -80, -78, -76, -74, -72, -70, -68, -66,
    -64, -62, -60, -58, -56, -54, -52, -50,
    -49, -47, -45, -43, -42, -40, -38, -36,
    -35, -33, -31, -30, -28, -27, -25, -23,
    -22, -20, -19, -17, -16, -14, -13, -11,
    -10, -8, -7, -6, -4, -3, -1, 0,
};

void InitTrack(struct SoundTrack *track)
{
    track->sequence = 0;
    track->cursor = 0;
    track->noteWait = 1;
    track->muted = 0;
    track->tie = 0;
    track->waitForChannels = 0;
    track->portamento = 0;
    track->condition = 1;
    track->channelMaskSet = 0;
    track->depth = 0;
    track->program = 0;
    track->priority = 64;
    track->volume = 127;
    track->expression = 127;
    track->volumeOffset = 0;
    track->pan = 0;
    track->panOffset = 0;
    track->pitchBend = 0;
    track->pitchOffset = 0;
    track->attack = 0xff;
    track->decay = 0xff;
    track->sustain = 0xff;
    track->release = 0xff;
    track->bendRange = 2;
    track->portamentoKey = 60;
    track->portamentoTime = 0;
    track->sweepPitch = 0;
    track->transpose = 0;
    track->channelMask = 0xffff;
    InitSoundModulation(&track->modulation);
    track->wait = 0;
    track->channels = 0;
}

void SetTrackCursor(struct SoundTrack *track, const unsigned char *sequence, u32 offset)
{
    track->sequence = sequence;
    track->cursor = track->sequence + offset;
}

void ResetPlayer(struct SoundPlayer *player, const struct SoundBank *bank)
{
    int i;

    player->paused = 0;
    player->bank = bank;
    player->tempo = 120;
    player->tempoRatio = 256;
    player->tempoCounter = 0;
    player->volume = 127;
    player->volumeOffset = 0;
    player->priority = 64;
    for (i = 0; i < PLAYER_TRACK_SLOTS; i++)
        player->tracks[i] = NO_TRACK_ID;
    if (Arm7SoundShared) {
        Arm7SoundShared->players[player->id].tick = 0;
        for (i = 0; i < 16; i++)
            Arm7SoundShared->players[player->id].variables[i] = -1;
    }
}

void ReleaseTrackChannels(struct SoundTrack *track, struct SoundPlayer *player, int release)
{
    struct SoundChannel *channel = track->channels;

    UpdateTrackChannels(track, player);
    while (channel) {
        if (IsSoundChannelActive(channel)) {
            if (release >= 0)
                SetChannelRelease(channel, release);
            channel->priority = 1;
            ReleaseSoundChannel(channel);
        }
        ClearChannelCallback(channel);
        channel = channel->next;
    }
    track->channels = 0;
}

void AdvanceSequence(struct SoundPlayer *player)
{
    int ticks = 0;

    while (player->tempoCounter >= 240) {
        player->tempoCounter -= 240;
        ticks++;
    }
    if (Arm7SoundShared)
        Arm7SoundShared->players[player->id].tick += ticks;

    while (ticks > 0) {
        if (StepSequence(player)) {
            FinishSequence(player);
            break;
        }
        ticks--;
    }

    /* Add the next interval in 8.8 fixed point. / 按 8.8 定点倍率计算下次增量。 */
    ticks = player->tempo;
    ticks *= player->tempoRatio;
    ticks >>= 8;
    player->tempoCounter += ticks;
}

/* Three assembly callers keep live values in r2 and r3 across this call.
 * 三处汇编调用依赖此函数保留 r2 和 r3。 */
struct SoundTrack *GetPlayerTrack(struct SoundPlayer *player, int index)
{
    int slot;

    if (index > PLAYER_TRACK_SLOTS - 1)
        return 0;
    slot = player->tracks[index];
    if (slot == NO_TRACK_ID)
        return 0;
    return &SoundState.tracks[slot];
}

void CloseSoundTrack(struct SoundTrack *track, struct SoundPlayer *player)
{
    ReleaseTrackChannels(track, player, -1);
}

void FreePlayerTrack(struct SoundPlayer *player, int index)
{
    struct SoundTrack *track = GetPlayerTrack(player, index);

    if (track) {
        CloseSoundTrack(track, player);
        SoundState.tracks[player->tracks[index]].allocated = 0;
        player->tracks[index] = NO_TRACK_ID;
    }
}

void FinishSequence(struct SoundPlayer *player)
{
    int i;

    for (i = 0; i < PLAYER_TRACK_SLOTS; i++)
        FreePlayerTrack(player, i);
    player->active = 0;
}

void OnTrackChannelEvent(struct SoundChannel *channel, int event, void *arg)
{
    struct SoundTrack *track = arg;
    struct SoundChannel *prev;

    /* The allocator passes the owning track back to this callback.
     * 通道分配时登记所属音轨，回调从该音轨的链表摘除通道。 */

    if (event == CHANNEL_RELEASED) {
        channel->priority = 1;
        ClearChannelCallback(channel);
    } else if (event == CHANNEL_FINISHED) {
        channel->priority = 0;
        ClearChannelCallback(channel);
    }

    if (track->channels == channel) {
        track->channels = channel->next;
    } else {
        for (prev = track->channels; prev->next; prev = prev->next) {
            if (prev->next == channel) {
                prev->next = channel->next;
                break;
            }
        }
    }
}

void UpdateTrackChannels(struct SoundTrack *track, struct SoundPlayer *player)
{
    struct SoundChannel *channel = track->channels;
    int volume = player->volumeOffset + (track->volumeOffset +
        (SoundVolumeTable[player->volume] + (SoundVolumeTable[track->volume] +
                                            SoundVolumeTable[track->expression])));
    int pan = track->pan + track->panOffset;
    int pitch = (track->pitchBend * (track->bendRange << 6)) >> 7;
    pitch += track->pitchOffset;

    if (pan < -128)
        pan = -128;
    else if (pan > 127)
        pan = 127;

    while (channel) {
        channel->volumeOffset = volume;
        channel->pitchOffset = pitch;
        channel->panOffset = pan;
        channel->modulation.params = track->modulation;
        channel = channel->next;
    }
}

void UpdatePlayerChannels(struct SoundPlayer *player)
{
    int i;

    for (i = 0; i < PLAYER_TRACK_SLOTS; i++) {
        struct SoundTrack *track = GetPlayerTrack(player, i);
        if (track)
            UpdateTrackChannels(track, player);
    }
}
