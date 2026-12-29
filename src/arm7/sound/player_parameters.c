#include "sound_driver.h"

void InvalidateBankData(u32 start, u32 end)
{
    int i;

    /* The command includes both ends of the bank range. / 音色库失效区间包含两端。 */
    for (i = 0; i < SOUND_PLAYER_COUNT; i++) {
        struct SoundPlayer *player = &SoundState.players[i];
        if (player->active && start <= (u32)player->bank && (u32)player->bank <= end)
            FinishSequence(player);
    }
}

static inline void SetParameter(void *base, u32 offset, u32 value, u32 width)
{
    switch (width) {
    case 1:
        *(unsigned char *)((unsigned char *)base + offset) = value;
        break;
    case 2:
        *(u16 *)((unsigned char *)base + offset) = value;
        break;
    case 4:
        *(u32 *)((unsigned char *)base + offset) = value;
        break;
    }
}

void SetPlayerParameter(u32 id, u32 offset, u32 value, u32 width)
{
    struct SoundPlayer *player = &SoundState.players[id];
    SetParameter(player, offset, value, width);
}

void SetTrackParameter(u32 id, u32 tracks, u32 offset, u32 value, u32 width)
{
    unsigned payload;
    asm { add payload, value, #0 }
    unsigned size = width;
    struct SoundPlayer *player = &SoundState.players[id];
    int i;

    /* GetPlayerTrack preserves the field offset in r2 and the slot in r3.
     * GetPlayerTrack 保留 r2 中的字段偏移和 r3 中的音轨序号。 */
    asm { mov r2, offset }
    for (i = 0; i < PLAYER_TRACK_SLOTS && tracks; i++, tracks >>= 1) {
        asm { mov r3, i }
        if (tracks & 1) {
            struct SoundTrack *track;
            unsigned field;
            asm {
                add r0, player, #0
                add r1, r3, #0
                bl GetPlayerTrack
                mov track, r0
                mov field, r2
            }
            if (track)
                SetParameter(track, field, payload, size);
        }
        asm { mov i, r3 }
    }
}
