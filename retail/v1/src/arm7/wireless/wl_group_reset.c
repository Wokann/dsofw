#include "wl_service_calls.h"
#include "wl_irq.h"
#include "wl_fragment.h"

extern u16 WlTxResetMasks[6];

void StartWlTx(int channel);
void CompleteWlTxSlot(unsigned channel);

void CountWlDirectTx(volatile u16 *frame)
{
    u32 *counters = WL_DEVICE->counters;
    counters[WL_TX_RETRIES] += (u16)(frame[2] & 255);
    if (!(frame[0] & 2)) {
        counters[WL_TX_SUCCESS]++;
        counters[WL_TX_UNICAST_COUNT]++;
    } else {
        counters[WL_TX_FAILURE]++;
    }

    WL_DEVICE->tx.slots[2].active = 0;
}

void FinishWlGroupTx(struct WlTxFrame *frame, int resume)
{
    WL_DEVICE->counters[WL_TX_GROUP_COUNT]++;
    FinishWlTx(&WL_DEVICE->buffers.queues[2], (struct DriverMessage *)frame - 1);

    WL_DEVICE->tx.slots[2].active = 0;
    /* Release slots 0 and 1 after the last buffered group frame.
     * 发完最后一帧缓存的组播数据后，恢复 0、1 号槽。 */
    if (!((volatile struct WlMacHeader *)(WL_DEVICE->tx.slots[2].frame + 6))->control.bits.moreData) {
        WL_TX_RESET = 8;
        WL_TX_SET = 5;
        if (resume) {
            if (WL_DEVICE->buffers.queues[1].count)
                StartWlTx(1);
            if (WL_DEVICE->buffers.queues[0].count)
                StartWlTx(0);
        }
    }
    if (WL_DEVICE->buffers.queues[2].count) {
        if (resume)
            StartWlTx(2);
    } else {
        ClearWlTrafficBit(0);
    }
}

void FinishWlReplySlot(struct WlTxSlot *slot)
{
    u16 retries = slot->frame[2] & 255;
    if (!retries)
        WL_DEVICE->counters[WL_REPLY_COUNT]++;
    else
        WL_DEVICE->counters[WL_REPLY_RETRIES] += retries;
    slot->completions++;

    slot->active = 0;
}

void ResetWlTxSlots45(void)
{
    struct WlTransmit *tx = &WL_DEVICE->tx;
    u32 saved = DisableWlIrqs(WL_QUEUE_IRQ);
    WL_TX_BUF_RESET = 0xc0;
    tx->slots[4].active = 0;
    tx->slots[5].active = 0;
    EnableWlIrqs(saved);
}

void CompleteWlTxSlot(unsigned channel);
