#include "radio_service.h"

static inline u16 SignalLevel(u32 sum)
{
    if (sum < 8)
        return 0;
    if (sum < 14)
        return 1;
    if (sum < 20)
        return 2;
    return 3;
}

u32 DivideRadioSignal(u32 sum, u32 count);

u16 RadioSignalLevel(const u8 *samples, u32 count)
{
    u32 i;
    u32 sum = 0;

    for (i = 0; i < count; i++)
        sum += samples[i];
    if (count)
        sum = DivideRadioSignal(sum, count);
    return SignalLevel(sum);
}
