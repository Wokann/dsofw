#include "wl_service_calls.h"
#include "wl_device.h"

void StartWlTx(int channel);

void CancelWlPeerTx(unsigned peer)
{
    struct DriverMessage *message;
    int cancelled = 0;
    unsigned channel;

    /* Skip management traffic and the frame currently on each TX slot.
     * 跳过管理帧队列及各发送槽正在处理的帧。 */
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    if (WL_DEVICE->settings.peers[peer].queued) {
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    if (GetWlPeerQueueLength(peer)) {
#endif
        for (channel = 0; channel < 3; channel += 2) {
            struct DriverMessage *next;

            message = WL_DEVICE->buffers.queues[channel].first;

            if (message == NO_MESSAGE)
                continue;
            do {
                struct WlTxFrame *frame;

                next = NextWlMessage(message);
                frame = (struct WlTxFrame *)message->data;

                if (frame->header.peer == peer && frame != WL_DEVICE->tx.slots[channel].source) {
                    frame->header.status = 2;
                    DecrementWlPeerQueue(frame);
                    FinishWlTx(&WL_DEVICE->buffers.queues[channel], message);
                    if (!cancelled)
                        cancelled = 1;
                }
            } while ((message = next) != NO_MESSAGE);
        }
    }
}

void CancelWlTxByAddress(const u16 *address)
{
    unsigned peer;

    if (address[0] & 1) {
        for (peer = 1; peer < WL_DEVICE->settings.peerLimit; peer++)
            CancelWlPeerTx(peer);
    } else {
        peer = FindWlPeer(address);
        if (peer != 0xff)
            CancelWlPeerTx(peer);
    }
}

void CancelAllWlTx(void)
{
#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    struct WlTransmit *tx = &WL_DEVICE->tx;
#endif
    switch (WL_DEVICE->link.mode) {
    case 1:
        CancelWlTxQueue(0, 1);
        CancelWlTxQueue(1, 0);
        CancelWlTxQueue(2, 1);

    #if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
        if (tx->slots[3].active) {
            tx->slots[3].active = 0;
            tx->slots[3].starts = tx->slots[3].starts - 1;
            FreeWlMessage(&WL_DEVICE->buffers.events, (struct DriverMessage *)tx->reply);
        }
    #endif

        break;
    case 2:
    case 3:
        CancelWlTxQueue(0, 1);
        CancelWlTxQueue(1, 0);
        CancelWlTxQueue(2, 0);
        break;
    default:
        CancelWlTxQueue(0, 0);
        CancelWlTxQueue(1, 0);
        CancelWlTxQueue(2, 0);
        break;
    }
}

void CancelWlTxQueue(unsigned channel, int reply)
{
    struct DriverMessage *next;
    struct DriverMessage *message = WL_DEVICE->buffers.queues[channel].first;

    if (message == NO_MESSAGE)
        return;
    do {
        struct WlTxFrame *frame;

        next = NextWlMessage(message);
        frame = (struct WlTxFrame *)message->data;

        if (channel != 2)
            DecrementWlPeerQueue(frame);
        frame->header.status = 2;
        if (reply)
            FinishWlTx(&WL_DEVICE->buffers.queues[channel], message);
    } while ((message = next) != NO_MESSAGE);
}

void QueueWlManagementFrame(struct WlTxFrame *frame)
{
    frame->header.peer = FindWlPeer(frame->header.destination);
    if (frame->header.peer == 0xff)
        frame->header.peer = 0;
    frame->header.queuedAt = WL_DEVICE->link.maintenanceTicks;
    if (frame->header.control & 0x4000)
        frame->header.length += 8;
    IncrementWlPeerQueue(frame);
    MoveWlMessage(&WL_DEVICE->buffers.events, &WL_DEVICE->buffers.queues[1],
                  (struct DriverMessage *)frame - 1);
    StartWlTx(1);
}
