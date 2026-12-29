#include "dma.h"

#define DMA_BASE 0x040000b0
#define DMA_HIGH(offset) (*(volatile unsigned short *)((offset) + DMA_BASE))
#define DMA_ENABLE 0x80000000UL
#define DMA_WORDS  0x04000000UL
#define DMA_FIXED  0x01000000UL
#define DMA_FILL ((volatile u32 *)0x040000e0)
#define WRAMCNT (*(volatile unsigned char *)0x04000247)

u32 Arm9DisableIrqReturnPriorMask(void);
u32 Arm9RestoreIrqMask(u32 mask);

static inline void WaitDma(volatile u32 *control)
{
    while (*control & DMA_ENABLE) {
    }
}

#if FW_REGION == INTL && FW_INTL_VERSION < 3
void DmaFill32(u32 channel, void *dst, u32 value, u32 size)
{
    if (size) {
        volatile u32 *control = (volatile u32 *)DMA_BASE + (channel * 3 + 2);
        volatile u32 *fill;

        WaitDma(control);
        fill = &DMA_FILL[channel];
        *fill = value;
        SetDmaChannelRegisters(channel, fill, dst, DMA_ENABLE | DMA_WORDS | DMA_FIXED | (size >> 2));
        WaitDma(control);
    }
}
#endif

void DmaCopy32(u32 channel, const void *src, void *dst, u32 size)
{
    if (size) {
        volatile u32 *control = (volatile u32 *)DMA_BASE + (channel * 3 + 2);

        WaitDma(control);
        SetDmaChannelRegisters(channel, src, dst, DMA_ENABLE | DMA_WORDS | (size >> 2));
        WaitDma(control);
    }
}

void DmaCopy16(u32 channel, const void *src, void *dst, u32 size)
{
    if (size) {
        volatile u32 *control = (volatile u32 *)DMA_BASE + (channel * 3 + 2);

        WaitDma(control);
        SetDmaChannelRegisters(channel, src, dst, DMA_ENABLE | (size >> 1));
        WaitDma(control);
    }
}

void StopDma(u32 channel)
{
    u32 mask = Arm9DisableIrqReturnPriorMask();

#if FW_REGION == INTL && FW_INTL_VERSION < 3
    volatile unsigned short *high = (volatile unsigned short *)DMA_BASE + (channel * 6 + 5);

    /* Clear timing and repeat before disabling the channel. / 先清除触发时机和重复位，再停用通道。 */
    *high &= ~0x3a00;
    *high &= ~0x8000;
    (void)*high;
    (void)*high;
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    u32 offset = (channel * 6 + 5) * sizeof(unsigned short);
    DMA_HIGH(offset) = DMA_HIGH(offset) & ~0x3a00;
    DMA_HIGH(offset) = DMA_HIGH(offset) & ~0x8000;
    (void)DMA_HIGH(offset);
    (void)DMA_HIGH(offset);
#endif

    Arm9RestoreIrqMask(mask);
}

void SetWramBank(unsigned mode)
{
    WRAMCNT = mode;
}
