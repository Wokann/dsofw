#include "wl_irq.h"

void HandleWlIrq(void)
{
    u32 pending;

    /* Drain enabled sources in priority order, then notify the BIOS.
     * 按顺序处理本次采样的中断，再次检查无待处理事件后通知 BIOS。 */
    for (;;) {
        pending = WL_IF & WL_IE;
        if (!pending)
            break;
        if (pending & 0x80)
            OnWlTxStart();
        if (pending & 0x40)
            OnWlRxStart();
        if (pending & 0x8000)
            OnWlPreBeacon();
        if (pending & 0x4000)
            OnWlBeacon();
        if (pending & 0x2000)
            OnWlPostBeacon();

    #if FW_REGION == INTL && FW_INTL_VERSION < 3
        if (pending & 0x20)
            OnWlRxIncrement();
        if (pending & 0x800)
            OnWlIrq11();
    #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
        if (pending & 0x800)
            CallWlIrq11();
    #endif

        if (pending & 8)
            OnWlTxCount();
        if (pending & 4)
            OnWlRxCount();
        if (pending & 1)
            OnWlRxEnd();

    #if FW_REGION == INTL && FW_INTL_VERSION < 3
        if (pending & 0x10)
            OnWlRxOverflow();
    #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
        if (pending & 0x30)
            OnWlRxCounters();
    #endif

        if (pending & 2)
            OnWlTxEnd();
        if (pending & 0x1000)
            OnWlSlot3End(1);
    }
    BIOS_IRQ_FLAGS |= WL_QUEUE_IRQ;
}

void OnWlPreBeacon(void);
