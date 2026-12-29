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

        if (pending & 0x20)
            OnWlRxIncrement();
        if (pending & 0x800)
            OnWlIrq11();

        if (pending & 8)
            OnWlTxCount();
        if (pending & 4)
            OnWlRxCount();
        if (pending & 1)
            OnWlRxEnd();

        if (pending & 0x10)
            OnWlRxOverflow();

        if (pending & 2)
            OnWlTxEnd();
        if (pending & 0x1000)
            OnWlSlot3End(1);
    }
    BIOS_IRQ_FLAGS |= WL_QUEUE_IRQ;
}

void OnWlPreBeacon(void);
