#include "dtcm.h"
#include "thread.h"

#pragma thumb off

#define IRQ_FLAGS_OFFSET ((u32)&((struct Dtcm *)0)->irqFlags)
#define IRQ_FLAGS (*(volatile u32 *)((u32)DtcmRuntimeStart + IRQ_FLAGS_OFFSET))

void WaitForIrq(int clear, u32 mask)
{
    u32 prior = Arm9DisableIrqReturnPriorMask();

    if (clear) {
    #if FW_REGION == INTL && FW_INTL_VERSION < 3
        IRQ_FLAGS &= ~mask;
    #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
        struct Dtcm *dtcm = GetDtcm();
        dtcm->irqFlags = dtcm->irqFlags & ~mask;
    #endif
    }
    Arm9RestoreIrqMask(prior);

    /* Other interrupts can also wake this queue. Check the requested flags again.
     * 其他中断也可能唤醒等待队列，醒来后仍要检查所需标志。 */
    while (!(mask & IRQ_FLAGS))
        SleepThread(&IrqWaitQueue);
}
