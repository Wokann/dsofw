#include "wl_driver_calls.h"
#include "wl_irq.h"

void WlSlot3Timeout(void *arg)
{
    u32 mask = DisableWlIrqs(WL_QUEUE_IRQ);
    u16 seq = WL_SEQ_NO;
    u32 count;

    WL_CONTROL_244 = 0x1000;
    for (count = 100; count; count--)
        if (seq != WL_SEQ_NO)
            break;
    WL_CONTROL_244 = 0;
    OnWlSlot3End(0);
    EnableWlIrqs(mask);
}
