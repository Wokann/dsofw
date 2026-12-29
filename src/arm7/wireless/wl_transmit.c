#include "wl_service_calls.h"
#include "wl_irq.h"
#include "wl_fragment.h"

#define WL_TX_LOCATION(i) WL_REGISTER(0x0a0 + (i) * 4)

void StartWlTx(int channel);
void CopyWlTxFrame(volatile u16 *frame, const struct DriverMessage *message);
int SetWlPowerState(unsigned state);
void WriteWlTxData(volatile u16 *dst, const u16 *src, u32 bytes);
void WriteWlFrame(volatile u16 *dst, const u16 *header, const u16 *payload, u32 bytes);
void WriteWlFrameWithGap(volatile u16 *dst, const u16 *header, const u16 *payload, u32 bytes);

void StartWlTx(int channel)
{
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    #define TX_LINK (WL_DEVICE->link)
    #define TX_QUEUE (WL_DEVICE->buffers.queues[channel])
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    struct WlLink *link = &WL_DEVICE->link;
    struct WlTransmit *tx = &WL_DEVICE->tx;
    struct WlTxSlot *slot = &tx->slots[channel];
    struct WlQueue *queue = &WL_DEVICE->buffers.queues[channel];
#define TX_LINK (*link)
#define TX_QUEUE (*queue)
#endif
    struct DriverMessage *message;
    struct DriverMessage *next;
    u32 saved;
    struct WlTxFrame *frame;
    unsigned peer;
    volatile u16 *dst;

    if (!TX_QUEUE.count)
        return;
    saved = DisableWlIrqs(WL_QUEUE_IRQ);

#if FW_REGION == INTL && FW_INTL_VERSION < 3
    int slotOffset = channel * sizeof(struct WlTxSlot);
    if (WL_DEVICE->tx.slots[channel].active) {
        EnableWlIrqs(saved);
        return;
    }
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    if (slot->active) {
        EnableWlIrqs(saved);
        return;
    }
#endif

    next = TX_QUEUE.first;
    for (;;) {
        if (next == NO_MESSAGE) {
            EnableWlIrqs(saved);
            return;
        }
        message = next;
        /* Completion can unlink this message while the queue is being scanned.
         * 完成回调可能摘除当前消息，先取下一项。 */
        next = NextWlMessage(message);
        frame = (struct WlTxFrame *)message->data;
        peer = frame->header.peer;
        if ((u16)(TX_LINK.maintenanceTicks - frame->header.queuedAt) > TX_LINK.lifetimeLimit) {
        #if FW_REGION == INTL && FW_INTL_VERSION < 3
            struct WlTxSlot *slot = &WL_DEVICE->tx.slots[channel];
            WL_DEVICE->tx.expiredFrames++;
        #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
            tx->expiredFrames++;
        #endif
            frame->header.status = 2;
            slot->completions++;
            RadioCallViaR2((u32)frame, WL_TX_NO_RESUME, slot->complete);
            continue;
        }
    #if FW_REGION == INTL && FW_INTL_VERSION < 3
        if (channel == 0) {
            /* Skip sleeping peers without discarding their pending data.
             * 跳过休眠节点，为其保留排队数据。 */
            if (!((WL_DEVICE->txAllowedPeers >> peer) & 1))
                continue;
            if (WL_DEVICE->settings.peers[peer].state != WL_ACTIVE) {
                frame->header.status = 2;
                FinishWlTx(&WL_DEVICE->buffers.queues[0], (struct DriverMessage *)frame - 1);
                DecrementWlPeerQueue(frame);
                continue;
            }
        }
    #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
        if (channel == 0 || (channel == 1 && GetWlPeerState(peer) == WL_ACTIVE)) {
            /* Skip sleeping peers without discarding their pending data.
             * 跳过休眠节点，为其保留排队数据。 */
            if (!CanTransmitToWlPeer(peer))
                continue;
            if (GetWlPeerState(peer) != WL_ACTIVE) {
                frame->header.status = 2;
                FinishWlTx(queue, (struct DriverMessage *)frame - 1);
                DecrementWlPeerQueue(frame);
                continue;
            }
        }
    #endif

        break;
    }

#if FW_REGION == INTL && FW_INTL_VERSION < 3
    WL_TX_FIELD(u16, 0, slotOffset, active) = 1;
    WL_TX_FIELD(u16, 0, slotOffset, starts)++;
    WL_TX_FIELD(struct WlTxFrame *, 0, slotOffset, source) = frame;
    dst = WL_TX_FIELD(volatile u16 *, 0, slotOffset, frame);
    if (WL_DEVICE->link.powerStateBit1 == 1)
        SetWlPowerState(2);
    CopyWlTxFrame(dst, message);
    if (WL_DEVICE->link.mode == 1 && WL_DEVICE->settings.peers[peer].queued > 1)
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    slot->active = 1;
    slot->starts++;
    slot->source = frame;
    dst = slot->frame;
    if (link->powerStateBit1 == 0)
        SetWlPowerState(2);
    CopyWlTxFrame(dst, message);
    if (link->mode == 1 && GetWlPeerQueueLength(peer) > 1)
#endif
        dst[6] |= 0x2000;
    /* Control frames and probe responses select different hardware options.
     * 控制帧和探测响应分别使用专门的硬件发送选项。 */
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    if ((frame->header.control & 12) == 4)
        WL_TX_LOCATION(channel) = 0xa000 | (u16)(((u32)dst & 0x3fff) >> 1);
    else if ((frame->header.control & 0xfc) == 0x50)
        WL_TX_LOCATION(channel) = 0x9000 | (u16)(((u32)dst & 0x3fff) >> 1);
    else
        WL_TX_LOCATION(channel) = 0x8000 | (u16)(((u32)dst & 0x3fff) >> 1);
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    unsigned control = frame->header.control;
    volatile u16 *location = &WL_TX_LOCATION(channel);
    unsigned offset = ((u32)dst & 0x3fff) >> 1;
    if ((control & 12) == 4)
        *location = 0xa000 | (u16)offset;
    else if ((control & 0xfc) == 0x50)
        *location = 0x9000 | (u16)offset;
    else
        *location = 0x8000 | (u16)offset;
#endif

    EnableWlIrqs(saved);
}
#undef TX_LINK
#undef TX_QUEUE

void StartWlGroupTx(void)
{
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    #define GROUP_SLOT (WL_DEVICE->tx.slots[2])
    #define GROUP_QUEUE (WL_DEVICE->buffers.queues[2])
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    struct WlTxSlot *slot = &WL_DEVICE->tx.slots[2];
    struct WlQueue *queue = &WL_DEVICE->buffers.queues[2];
#define GROUP_SLOT (*slot)
#define GROUP_QUEUE (*queue)
#endif
    volatile u16 *dst;
    u32 saved;
    struct DriverMessage *message;
    unsigned count = GROUP_QUEUE.count;

    if (!count)
        return;
    saved = DisableWlIrqs(WL_QUEUE_IRQ);
    if (GROUP_SLOT.active) {
        EnableWlIrqs(saved);
        return;
    }
    GROUP_SLOT.active = 1;
    GROUP_SLOT.starts++;
    message = GROUP_QUEUE.first;
    dst = GROUP_SLOT.frame;
    GROUP_SLOT.source = (struct WlTxFrame *)message->data;
    CopyWlTxFrame(dst, message);
    if (count > 1)
        dst[6] |= 0x2000;
    WL_TX_LOCATION(2) = 0x8000 | (((u32)dst & 0x3fff) >> 1);
    EnableWlIrqs(saved);
}
#undef GROUP_SLOT
#undef GROUP_QUEUE

void CopyWlTxFrame(volatile u16 *dst, const struct DriverMessage *message)
{
    const struct WlTxFrame *frame = (const struct WlTxFrame *)message->data;

    /* Operation 0xffff carries the payload inline. Other messages supply a pointer.
     * 操作码 0xffff 的正文紧跟帧头，其他消息通过指针提供正文。 */
    if (frame->header.control & 0x4000) {
        if (message->operation == 0xffff)
            WriteWlFrameWithGap(dst, &frame->header.status, &frame->body.firstWord, frame->header.bodyLength);
        else
            WriteWlFrameWithGap(dst, &frame->header.status, frame->body.external, frame->header.bodyLength);
        /* The copy leaves four bytes between the MAC header and payload.
         * 复制时在 MAC 头和正文之间留出四字节。 */
        dst[18] = WL_RANDOM + (WL_RANDOM << 8);
        dst[19] = (WL_RANDOM & 255) | WL_DEVICE->settings.keyIndex << 14;
        if (WL_DEVICE->rxOptions & 8) {
            volatile u16 *tail = (volatile u16 *)(((u32)(dst + 6) + frame->header.length - 7) & ~1);
            tail[0] = 0;
            tail[1] = 0;
        }
    } else {
        if (message->operation == 0xffff)
            WriteWlTxData(dst, &frame->header.status, frame->header.bodyLength + 36);
        else
            WriteWlFrame(dst, &frame->header.status, frame->body.external, frame->header.bodyLength);
    }
    if (WL_DEVICE->rxOptions & 4) {
        volatile u16 *guard = (volatile u16 *)(((u32)(dst + 6) + frame->header.length - 1) & ~3);
        guard[0] = 0xb6b8;
        guard[1] = 0x1d46;
    }
}

void FinishWlDataTx(struct WlTxFrame *frame, int resume)
{
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    u32 *counters = WL_DEVICE->counters;
    struct DriverMessage *message = (struct DriverMessage *)frame - 1;
    unsigned peer;

    DecrementWlPeerQueue(frame);
    if (!(frame->header.status & 2)) {
        counters[WL_TX_SUCCESS]++;
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    struct WlQueue *queue = &WL_DEVICE->buffers.queues[0];
    struct WlLink *link = &WL_DEVICE->link;
    volatile u32 *counters = WL_DEVICE->counters;
    struct DriverMessage *message = (struct DriverMessage *)frame - 1;

    DecrementWlPeerQueue(frame);
    if (!(frame->header.status & 2)) {
        counters[WL_TX_SUCCESS] = counters[WL_TX_SUCCESS] + 1;
#endif

        /* With To DS set, address 3 carries the final destination.
         * To DS 置位时，第三个地址才是最终目的地址。 */
        if (((struct WlMacHeader *)&frame->header.control)->control.bits.toDs) {
            if (frame->header.addr3[0] & 1)
    #if FW_REGION == INTL && FW_INTL_VERSION < 3
                counters[WL_TX_GROUP_COUNT]++;
            else
                counters[WL_TX_UNICAST_COUNT]++;
        } else {
            if (frame->header.destination[0] & 1)
                counters[WL_TX_GROUP_COUNT]++;
            else
                counters[WL_TX_UNICAST_COUNT]++;
    #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
                counters[WL_TX_GROUP_COUNT] = counters[WL_TX_GROUP_COUNT] + 1;
            else
                counters[WL_TX_UNICAST_COUNT] = counters[WL_TX_UNICAST_COUNT] + 1;
        } else {
            if (frame->header.destination[0] & 1)
                counters[WL_TX_GROUP_COUNT] = counters[WL_TX_GROUP_COUNT] + 1;
            else
                counters[WL_TX_UNICAST_COUNT] = counters[WL_TX_UNICAST_COUNT] + 1;
    #endif
        }
    } else {
#if FW_REGION == INTL && FW_INTL_VERSION < 3
        counters[WL_TX_FAILURE]++;
    }
    if (((struct WlMacHeader *)&frame->header.control)->control.bits.protectedFrame)
        counters[WL_TX_PROTECTED_COUNT]++;
    FinishWlTx(&WL_DEVICE->buffers.queues[0], message);
    WL_DEVICE->tx.slots[0].active = 0;
    peer = frame->header.peer;
    if (((WL_DEVICE->powerSavePeers >> peer) & 1) && !(frame->header.control & 0x2000) &&
        WL_DEVICE->settings.peers[peer].state == WL_ACTIVE)
        WL_DEVICE->txAllowedPeers &= ~(1 << peer);
    if (resume) {
        if (WL_DEVICE->buffers.queues[0].count)
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
        counters[WL_TX_FAILURE] = counters[WL_TX_FAILURE] + 1;
    }
    if (((struct WlMacHeader *)&frame->header.control)->control.bits.protectedFrame)
        counters[WL_TX_PROTECTED_COUNT] = counters[WL_TX_PROTECTED_COUNT] + 1;
    FinishWlTx(queue, message);
    WL_DEVICE->tx.slots[0].active = 0;
    if (IsWlPeerPowerSaving(frame->header.peer) && !(frame->header.control & 0x2000))
        SuspendWlPeerTx(frame->header.peer);
    if (resume) {
        if (queue->count)
#endif
            StartWlTx(0);
        /* Modes 2 and 3 may return to power save when the parent queue drains.
         * 模式 2、3 下，父节点队列清空后可恢复省电。 */
    #if FW_REGION == INTL && FW_INTL_VERSION < 3
        else if ((u16)(WL_DEVICE->link.mode + 0xfffe) <= 1 && WL_DEVICE->link.state == WL_ACTIVE &&
                 WL_DEVICE->link.powerSave && !WL_DEVICE->settings.peers[WL_DEVICE->link.parentPeer].queued &&
                 !WL_DEVICE->link.pendingTraffic)
    #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
        else if ((u16)(link->mode + 0xfffe) <= 1 && link->state == WL_ACTIVE &&
                 link->powerSave && !GetWlPeerQueueLength(link->parentPeer) &&
                 !link->pendingTraffic)
    #endif
            SetWlPowerState(1);
    }
}
