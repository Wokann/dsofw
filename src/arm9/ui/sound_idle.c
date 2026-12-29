#include "player_manager.h"
#include "sound_shared.h"
#include "ui_sound.h"

extern u32 SoundIdleFrames;

void CheckIdleChannels(void)
{
    u16 mask = ReadChannelMask();
    int playing = 0;
    int i = 0;
    /* Wait for the initial delay and then for both channels and players to go idle.
     * 先等待启动延时，再检查声道和播放器是否都已空闲。 */
    if (SoundIdleFrames < 30)
        SoundIdleFrames++;
    if (SoundIdleFrames >= 30) {
        while (!playing && i < 16u) {
            playing += GetPlayerUseCount(i++);
        }
        if (!(mask & 0xfff5) && !playing) {
            SoundIdleFrames++;
            if (SoundIdleFrames >= 40) {
                StartChatBufferProcessor();
                SoundIdleFrames = 0;
            }
        } else {
            SoundIdleFrames = 30;
        }
    }
}
