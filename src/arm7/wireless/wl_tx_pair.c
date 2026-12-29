#include "wl_driver_calls.h"
#include "wl_irq.h"

void ResetWlTxPair(void)
{
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    #define TX_SLOTS (WL_DEVICE->tx.slots)
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    struct WlTransmit *tx = &WL_DEVICE->tx;
#define TX_SLOTS (tx->slots)
#endif
    int pending = 0;
    ResetWlTxSlot(1);
    ResetWlTxSlot(0);
    if (TX_SLOTS[1].frame[0])
        pending = 1;
    else
        TX_SLOTS[1].active = 0;
    if (TX_SLOTS[0].frame[0])
        pending = 1;
    else
        TX_SLOTS[0].active = 0;
#undef TX_SLOTS
    if (pending)
        ScheduleWlTask(0, 14);
    ScheduleWlTask(0, 20);
}
