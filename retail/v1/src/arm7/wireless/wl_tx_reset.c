#include "wl_service_calls.h"
#include "wl_irq.h"
#include "wl_fragment.h"

extern u16 WlTxResetMasks[6];

void CompleteWlTxSlot(unsigned channel);

void CompleteWlTxSlot(unsigned channel)
{
    struct WlTxSlot *slot = &WL_DEVICE->tx.slots[channel];

    if (slot->active) {
        u16 status = slot->frame[0];
        if (!status)
            slot->source->header.status = 2;
        else
            slot->source->header.status = status;
        RadioCallViaR2((u32)slot->source, WL_TX_NO_RESUME, slot->complete);
    }
}

void ResetWlTxSlot(unsigned channel)
{
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    struct WlTxSlot *slot = &WL_DEVICE->tx.slots[channel];
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    struct WlTransmit *tx = &WL_DEVICE->tx;
    struct WlTxSlot *slot = &tx->slots[channel];
#endif
    u32 saved = DisableWlIrqs(WL_QUEUE_IRQ);
    /* Preserve the retry count before reusing the hardware slot.
     * 硬件槽复用前，先取回未加密帧的重试计数。 */
    WL_TX_BUF_RESET = WlTxResetMasks[channel];

#if FW_REGION == INTL && FW_INTL_VERSION < 3
    if (WL_DEVICE->tx.slots[channel].active && !(slot->source->header.control & 0x4000))
        slot->source->header.retries = slot->frame[2];
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    if (tx->slots[channel].active) {
        if (!(slot->source->header.control & 0x4000))
            slot->source->header.retries = slot->frame[2];
        slot->source->header.sequence = slot->frame[17];
    }
#endif

    EnableWlIrqs(saved);
}
