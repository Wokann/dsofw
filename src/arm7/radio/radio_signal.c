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

#if FW_REGION == INTL && FW_INTL_VERSION < 3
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
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
void PushRadioSignal(u8 sample)
{
    RadioService.signalHistory[RadioService.signalIndex] = sample;
    RadioService.signalIndex = (RadioService.signalIndex + 1) & 15;
}

/* Seed the entire window with the association sample.
 * 入网时用首次采样填满窗口。 */
void InitRadioSignalHistory(u8 sample)
{
    int i;

    for (i = 0; i < 16; i++)
        RadioService.signalHistory[i] = sample;
    RadioService.signalIndex = 0;
}

u16 AverageRadioSignalLevel(void)
{
    int i;
    u32 sum = 0;

    for (i = 0; i < 16; i++)
        sum += RadioService.signalHistory[i];
    return ClassifyRadioSignal(sum / 16);
}

u16 ClassifyRadioSignal(u32 sum)
{
    return SignalLevel(sum);
}
#endif
