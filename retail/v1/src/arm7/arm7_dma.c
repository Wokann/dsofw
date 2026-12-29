#include "arm7_thread.h"
#include "dma.h"

#define DMA_BASE 0x040000b0
#define DMA_ENABLE 0x80000000UL
#define DMA_FIXED  0x01000000UL
#define DMA_FILL ((volatile u32 *)0x0380ffe0)

#define DMA_CHANNELS ((volatile struct DmaChannel *)DMA_BASE)

static inline void WaitDma(volatile u32 *control)
{
    while (*control & DMA_ENABLE) {
    }
}

static inline void StartDma(u32 channel, const volatile void *src, void *dst, u32 control)
{
    volatile struct DmaChannel *regs = &DMA_CHANNELS[channel];

    regs->source = src;
    regs->destination = dst;
    regs->control = control;
    /* ARM7 reads back channel 0 once, even when another channel starts.
     * 启动任意通道后，ARM7 均回读一次通道 0 的源地址。 */
    (void)DMA_CHANNELS[0].source;
}

void Arm7DmaFill16(u32 channel, void *dst, u32 value, u32 size)
{
    if (size) {
        volatile u32 *control = (volatile u32 *)DMA_BASE + (channel * 3 + 2);
        volatile u32 *fill;
        u32 mask;

        WaitDma(control);
        /* Each channel reads its fill value from a fixed word in ARM7 WRAM.
         * 每个通道在 ARM7 WRAM 中各有一个固定的填充值槽。 */
    #if FW_REGION == INTL && FW_INTL_VERSION < 3
        fill = &DMA_FILL[channel];
        *fill = value;
        mask = Arm7DisableIrq();
    #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
        /* V3 also protects the fill slot write. / V3 将填充值写入也纳入中断保护。 */
        mask = Arm7DisableIrq();
        fill = &DMA_FILL[channel];
        *fill = value;
    #endif

        StartDma(channel, fill, dst, DMA_ENABLE | DMA_FIXED | (size >> 1));
        Arm7RestoreIrq(mask);
        WaitDma(control);
    }
}

void Arm7DmaCopy16(u32 channel, const void *src, void *dst, u32 size)
{
    if (size) {
        volatile u32 *control = (volatile u32 *)DMA_BASE + (channel * 3 + 2);
        u32 mask;

        WaitDma(control);
        mask = Arm7DisableIrq();
        StartDma(channel, src, dst, DMA_ENABLE | (size >> 1));
        Arm7RestoreIrq(mask);
        WaitDma(control);
    }
}

void Arm7WaitDma(u32 channel)
{
    volatile u32 *control = (volatile u32 *)DMA_BASE + (channel * 3 + 2);

    WaitDma(control);
}

void Arm7StopDma(int channel)
{
    u32 mask = Arm7DisableIrq();
    volatile unsigned short *high = (volatile unsigned short *)DMA_BASE + (channel * 6 + 5);

    /* Clear the ARM7 timing and repeat bits before disabling DMA.
     * 停用 DMA 前先清除 ARM7 的触发时机位和重复位。 */
    *high &= ~0x3200;
    *high &= ~0x8000;
    (void)*high;
    (void)*high;
    Arm7RestoreIrq(mask);
}
