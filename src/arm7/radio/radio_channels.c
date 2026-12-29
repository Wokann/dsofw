#include "radio.h"

int DivideChannelRange(int value, int divisor);
u64 DivideChannelStep(int value, int divisor);

u16 SelectScanChannels(u16 available)
{
    int channels, high, low, mid, width, i;

    channels = (u16)(available & 0x1fff);
    if (!channels)
        return 0;
    for (low = 0; low < 16; low++) {
        if (channels & (1 << low))
            break;
    }
    for (high = 15; high; high--) {
        if (channels & (1 << high))
            break;
    }

    /* Keep selected channels at least five apart. / 保留的信道编号至少相差 5。 */
    width = high - low;
    if (width < 5)
        return 1 << low;

    /* Search from the midpoint, then +1, -1, +2, -2, ...
     * 从中点向两边交替搜索。除法的余数由 r1 返回。 */
    mid = DivideChannelRange(high + low, 2);
    for (i = 0; i < width; i++) {
        int parity = DivideChannelStep(i, 2) >> 32;
        mid += i * (parity * 2 - 1);
        if (channels & (1 << mid))
            break;
    }
    if (high - mid < 5 || mid - low < 5)
        return (1 << low) | (1 << high);
    return (1 << low) | ((1 << high) | (1 << mid));
}

unsigned char DecodeRadioSignal(unsigned char sample)
{
    if (sample & 2)
        return sample >> 2;
    return (sample >> 2) + 25;
}
