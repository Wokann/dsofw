#include "sound_driver.h"

int UpdateModulation(struct SoundChannel *channel, int tick)
{
    long long value = GetModulation(&channel->modulation);

    /* Volume uses 60 units per step, pitch and pan use 64. Advance after sampling.
     * 音量按 60 缩放，音高和声像按 64 缩放。取值后才推进相位。 */
    if (value != 0) {
        switch (channel->modulation.params.type) {
        case 1:
            value = MultiplySoundValue(value, 60);
            break;
        case 0:
            value *= 64;
            break;
        case 2:
            value *= 64;
            break;
        }
        value >>= 14;
    }
    if (tick)
        StepModulation(&channel->modulation);
    return (int)value;
}
