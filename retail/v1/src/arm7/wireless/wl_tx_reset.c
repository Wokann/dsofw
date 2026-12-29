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
    struct WlTxSlot *slot = &WL_DEVICE->tx.slots[channel];
    u32 saved = DisableWlIrqs(WL_QUEUE_IRQ);
    /* Preserve the retry count before reusing the hardware slot.
     * 硬件槽复用前，先取回未加密帧的重试计数。 */
    WL_TX_BUF_RESET = WlTxResetMasks[channel];

    if (WL_DEVICE->tx.slots[channel].active && !(slot->source->header.control & 0x4000))
        slot->source->header.retries = slot->frame[2];

    EnableWlIrqs(saved);
}
