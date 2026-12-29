#include "wl_device.h"

#if FW_REGION == INTL && FW_INTL_VERSION < 3
    #define RX_STATS(i) (*(volatile u16 *)(0x048081b0 + (i) * 2))
    #define TX_ERRORS (*(volatile u16 *)0x048081c0)
    #define CMD_STATS(i) (*(volatile u16 *)(0x048081d0 + (i) * 2))
    #define STAT_LOW(x) (u16)((x) & 0xff)
    #define STAT_HIGH(x) (u16)((x) >> 8)
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    #define RX_STATS(i) stats[i]
    #define TX_ERRORS stats[8]
    #define CMD_STATS(i) stats[16 + (i)]
    #define STAT_LOW(x) ((x) & 0xff)
    #define STAT_HIGH(x) ((x) >> 8)
#endif

void FillWlCounters(u32 value, void *dst, u32 size);
void AccumulateWlCounters(void);

void ClearWlCounters(void)
{
    AccumulateWlCounters();
    volatile u32 zero = 0;
    FillWlCounters(zero, WL_DEVICE->counters, sizeof(WL_DEVICE->counters));
}

void AccumulateWlCounters(void)
{
    u32 *counts = WL_DEVICE->counters;
    u16 pair;
#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    volatile u16 *stats = (volatile u16 *)0x048081b0;
#endif

    /* Read each pair once. The two bytes feed separate counters.
     * 每组寄存器只读一次，高低字节分别累加。 */
    pair = RX_STATS(0);
    counts[20] += STAT_LOW(pair);
    pair = RX_STATS(1);
    counts[19] += STAT_HIGH(pair);
    counts[23] += STAT_LOW(pair);
    pair = RX_STATS(2);
    counts[22] += STAT_HIGH(pair);
    counts[21] += STAT_LOW(pair);
    pair = RX_STATS(3);
    counts[24] += STAT_HIGH(pair);
    counts[14] += STAT_LOW(pair);
    pair = RX_STATS(4);
    counts[18] += STAT_LOW(pair);
    pair = RX_STATS(5);
    counts[8] += STAT_LOW(pair);
    pair = RX_STATS(6);
    counts[12] += STAT_HIGH(pair);
    counts[17] += STAT_LOW(pair);
    pair = RX_STATS(7);
    counts[15] += STAT_LOW(pair);
    counts[16] += STAT_HIGH(pair);

    pair = TX_ERRORS;
    counts[3] += STAT_LOW(pair);

    pair = CMD_STATS(0);
    counts[30] += STAT_HIGH(pair);
    pair = CMD_STATS(1);
    counts[31] += STAT_LOW(pair);
    counts[32] += STAT_HIGH(pair);
    pair = CMD_STATS(2);
    counts[33] += STAT_LOW(pair);
    counts[34] += STAT_HIGH(pair);
    pair = CMD_STATS(3);
    counts[35] += STAT_LOW(pair);
    counts[36] += STAT_HIGH(pair);
    pair = CMD_STATS(4);
    counts[37] += STAT_LOW(pair);
    counts[38] += STAT_HIGH(pair);
    pair = CMD_STATS(5);
    counts[39] += STAT_LOW(pair);
    counts[40] += STAT_HIGH(pair);
    pair = CMD_STATS(6);
    counts[41] += STAT_LOW(pair);
    counts[42] += STAT_HIGH(pair);
    pair = CMD_STATS(7);
    counts[43] += STAT_LOW(pair);
    counts[44] += STAT_HIGH(pair);
}
