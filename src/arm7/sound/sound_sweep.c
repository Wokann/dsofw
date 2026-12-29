#include "sound_driver.h"

long long DivideSoundValue(long long value, long long divisor);

int UpdateSweepPitch(struct SoundChannel *channel, int tick)
{
    int pitch;

    if (channel->sweepPitch == 0)
        return 0;
    if (channel->sweepCounter >= channel->sweepLength)
        return 0;
    /* Scale the pitch offset by the fraction of the sweep still to play.
     * 按剩余滑音时长占比计算音高偏移。 */
    pitch = DivideSoundValue(MultiplySoundValue(channel->sweepPitch, channel->sweepLength - channel->sweepCounter),
                             channel->sweepLength);
    if (tick)
        channel->sweepCounter++;
    return pitch;
}
