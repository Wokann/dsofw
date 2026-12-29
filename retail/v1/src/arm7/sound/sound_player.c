#include "sound_driver.h"

/* MWCC emits these C functions in reverse order. / MWCC 按声明逆序排列这两个 C 函数。 */
void SetTrackChannelMask(u32 id, u32 tracks, u32 channels)
{
    struct SoundPlayer *player = &SoundState.players[id];
    int i = 0;

    channels = (u16)channels;
    for (; i < PLAYER_TRACK_SLOTS && tracks; i++, tracks >>= 1) {
        /* Keep the channel mask in r2 and the slot in r3 across GetPlayerTrack.
         * 调用 GetPlayerTrack 时，r2 保留声道掩码，r3 保留音轨序号。 */
        asm {
            mov r3, i
            mov r2, channels
        }
        if (tracks & 1) {
            struct SoundTrack *track;
            asm {
                add r0, player, #0
                add r1, r3, #0
                bl GetPlayerTrack
                mov channels, r2
                add track, r0, #0
            }
            if (track) {
                track->channelMask = channels;
                track->channelMaskSet = 1;
            }
        }
        asm {
            mov i, r3
            mov channels, r2
        }
    }
}

void InvalidateSequenceData(u32 start, u32 end)
{
    int i, j;

    /* One cursor in the inclusive range stops the entire player.
     * 任一音轨游标落入闭区间，就停止整个播放器。 */
    i = 0;
    do {
        struct SoundPlayer *player = &SoundState.players[i];

        if (!player->active)
            continue;
        /* GetPlayerTrack preserves the player in r3 and the slot in r2.
         * GetPlayerTrack 保留 r3 中的播放器和 r2 中的音轨序号。 */
        asm { mov r3, player }
        for (j = 0; j < PLAYER_TRACK_SLOTS; j++) {
            struct SoundTrack *track;
            asm {
                mov r2, j
                add r0, r3, #0
                add r1, r2, #0
                bl GetPlayerTrack
                mov j, r2
                mov track, r0
            }
            if (track && start <= (u32)track->cursor && (u32)track->cursor <= end) {
                asm { mov player, r3 }
                FinishSequence(player);
                break;
            }
        }
    } while (++i < SOUND_PLAYER_COUNT);
}
