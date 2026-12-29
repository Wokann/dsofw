#include "dma.h"

#define DMA_CHANNELS ((volatile struct DmaChannel *)0x040000b0)

u32 Arm9DisableIrqReturnPriorMask(void);
u32 Arm9RestoreIrqMask(u32 mask);

void SetDmaChannelRegisters(u32 channel, const volatile void *src, void *dst, u32 control)
{
    u32 prior = Arm9DisableIrqReturnPriorMask();
    volatile struct DmaChannel *regs = &DMA_CHANNELS[channel];

    regs->source = src;
    regs->destination = dst;
    regs->control = control;
    /* Both reads use channel 0, regardless of the selected channel.
     * 配置任意通道后，均回读两次通道 0 的源地址。 */
    (void)DMA_CHANNELS[0].source;
    (void)DMA_CHANNELS[0].source;
    Arm9RestoreIrqMask(prior);
}
