#include "sound_driver.h"

void InitSequenceState(void)
{
    int i;

    for (i = 0; i < SOUND_PLAYER_COUNT; i++) {
        struct SoundPlayer *player = &SoundState.players[i];
        player->active = 0;
        player->id = i;
    }
    for (i = 0; i < SOUND_TRACK_COUNT; i++)
        SoundState.tracks[i].allocated = 0;
}

void UpdateSoundSequences(int tick)
{
    u32 mask = 0;
    struct SoundPlayer *player;
    int i;

    for (i = 0; i < SOUND_PLAYER_COUNT; i++) {
        player = &SoundState.players[i];
        if (player->active) {
            if (tick && !player->paused)
                AdvanceSequence(player);
            UpdatePlayerChannels(player);
            if (player->active)
                mask |= 1 << i;
        }
    }
    if (Arm7SoundShared)
        Arm7SoundShared->playerMask = mask;
}

void StartSequence(u32 id, const unsigned char *sequence, u32 offset, const struct SoundBank *bank)
{
    struct SoundPlayer *player = &SoundState.players[id];
    struct SoundTrack *track;
    int index;

    if (player->active)
        FinishSequence(player);
    ResetPlayer(player, bank);
    index = AllocateSoundTrack();
    if (index < 0)
        return;
    track = &SoundState.tracks[index];
    InitTrack(track);
    SetTrackCursor(track, sequence, offset);
    player->tracks[0] = index;
    CacheSequenceData(track->cursor);

    /* Only a leading track allocation command consumes the header.
     * 仅在首条指令是音轨分配命令时读走掩码，否则退回首字节。 */
    if (ReadSequenceByte(track) != 0xfe) {
        track->cursor--;
    } else {
        u16 tracks = ReadSequenceHalfword(track) >> 1;
        int i;
        for (i = 1; tracks; i++, tracks >>= 1) {
            if (tracks & 1) {
                index = AllocateSoundTrack();
                if (index < 0)
                    break;
                InitTrack(&SoundState.tracks[index]);
                player->tracks[i] = index;
            }
        }
    }

    player->active = 1;
    if (Arm7SoundShared)
        Arm7SoundShared->playerMask |= 1 << id;
}

void StopSequence(u32 id)
{
    struct SoundPlayer *player = &SoundState.players[id];

    if (player->active) {
        FinishSequence(player);
        if (Arm7SoundShared)
            Arm7SoundShared->playerMask &= ~(1 << id);
    }
}

void PauseSequence(u32 id, u32 pause)
{
    struct SoundPlayer *player = &SoundState.players[id];
    int i;

    player->paused = pause;
    if (pause) {
        for (i = 0; i < PLAYER_TRACK_SLOTS; i++) {
            struct SoundTrack *track = GetPlayerTrack(player, i);
            if (track)
                ReleaseTrackChannels(track, player, 127);
        }
    }
}

void SetTrackMute(u32 id, u32 tracks, u32 mute)
{
    struct SoundPlayer *player = &SoundState.players[id];
    int i;

    for (i = 0; i < PLAYER_TRACK_SLOTS && tracks; i++, tracks >>= 1) {
        if (tracks & 1) {
            struct SoundTrack *track = GetPlayerTrack(player, i);
            if (track) {
                if (mute)
                    ReleaseTrackChannels(track, player, 127);
                track->muted = mute;
            }
        }
    }
}
