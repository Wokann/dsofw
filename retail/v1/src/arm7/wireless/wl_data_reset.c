#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    #define FinishWlTxSlot3 FinishWlTxSlot3Veneer
#endif

#include "wl_service_calls.h"
#include "wl_irq.h"
#include "wl_fragment.h"

extern u16 WlTxResetMasks[6];

void FinishWlTxSlot3(void);
void CompleteWlTxSlot(unsigned channel);

void ResetWlTxSlot3(void)
{
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    u32 saved = DisableWlIrqs(WL_QUEUE_IRQ);
    WL_TX_BUF_RESET = 2;
    if (WL_DEVICE->tx.slots[3].active)
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    struct WlTransmit *tx = &WL_DEVICE->tx;
    u32 saved = DisableWlIrqs(WL_QUEUE_IRQ);
    WL_TX_BUF_RESET = 2;
    if (tx->slots[3].active)
#endif
        FinishWlTxSlot3();
    EnableWlIrqs(saved);
}

void ResetWlDataTx(void)
{
    struct WlTransmit *tx = &WL_DEVICE->tx;
    u32 saved = DisableWlIrqs(WL_QUEUE_IRQ);
    if (WL_DEVICE->link.mode == 1) {
        WL_TX_BUF_RESET = 9;
        if (tx->slots[2].active)
            CompleteWlTxSlot(2);
        CancelWlTxQueue(2, 1);
    } else {
        WL_TX_BUF_RESET = 1;
    }
    if (tx->slots[0].active)
        CompleteWlTxSlot(0);
    CancelWlTxQueue(0, 1);
    EnableWlIrqs(saved);
}

void CompleteWlTxSlot(unsigned channel);
