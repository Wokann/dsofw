#include "wl_irq.h"

void OnWlTxEnd(void)
{
    struct WlTransmit *tx = &WL_DEVICE->tx;
    u32 status;

    WL_IF = 2;
    if (WL_DEVICE->link.state == WL_TEST_FRAMES) {
        ContinueWlFrameTest();
        return;
    }
    status = WL_TX_STATUS & 0xf00;
    switch (status) {
    case 0x300:
        if (tx->flags & 2)
            ResetWlTxPair();
        WL_DEVICE->counters[WL_TX_BEACON_COUNT]++;
        ScheduleWlTask(0, WL_BEACON_SENT);
        break;
    case 0x800:
        if (tx->retryLimit <= (u16)(tx->slots[3].frame[2] & 255)) {
            WL_TX_RESET = 2;

            tx->retryStops++;
        }
        tx->reply->batch.retries++;

        break;
    case 0xb00: {
        u16 mask = tx->replyMask;
        u16 peers = tx->slots[3].frame[1];
        u8 *p = tx->reply->batch.frames;

        if (peers > 1 && WL_DEVICE->settings.option4 && !(WL_RF_PINS & 1))
            WL_CONTROL_290 ^= 1;
        if (WL_DEVICE->rxOptions & 0x40) {
            /* Only peers in the original mask have a record in the reply.
             * 只有原掩码中置位的节点才占用应答记录。 */
            while (peers > 1) {
                peers >>= 1;
                if (peers & 1)
                    ((struct ChildFrame *)p)->retries++;
                mask >>= 1;
                if (mask & 1)
                    p += tx->reply->batch.stride;
            }
        }
        break;
    }
    }
    if (status != 0x800 && !(WL_TX_REQUESTS & 2)) {
        if (WL_DEVICE->tx.slots[3].active) {
            WL_TX_BUF_RESET = 2;
            WL_REGISTER(0x048) = 0;
            if (!(WL_IF & 0x1000))
                OnWlSlot3End(2);
            else
                WL_DEVICE->tx.pendingSlot3Ends++;
            WL_DEVICE->tx.slot3Restarts++;
        }

        WL_TX_SET = 2;
    }
    ScheduleWlTask(0, WL_TX_COMPLETE);
}
