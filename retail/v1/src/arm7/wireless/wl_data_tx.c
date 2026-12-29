#include "wl_service_calls.h"
#include "wl_frame.h"

void StartWlTx(int channel);

static inline void SetWlDataLength(struct WlTxFrame *frame, struct WlLink *link, struct WlSettings *config)
{
    /* Null data omits both the payload and the privacy overhead.
     * 空数据帧没有载荷，也不计入加密开销。 */
    if (!frame->header.bodyLength) {
        frame->header.control = (link->frameControl | 0x40) & ~0x4000;
        frame->header.length = WL_MAC_OVERHEAD;
    } else {
        frame->header.control = link->frameControl;
    #if FW_REGION == INTL && FW_INTL_VERSION < 3
        if (!WL_DEVICE->settings.privacyMode)
    #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
        if (!config->privacyMode)
    #endif
            frame->header.length = frame->header.bodyLength + WL_MAC_OVERHEAD;
        else
            frame->header.length = frame->header.bodyLength + WL_MAC_OVERHEAD + 8;
    }
}

int WlCommand100(struct DriverMessage *request, struct DriverReply *reply)
{
    struct WlLink *link = &WL_DEVICE->link;
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    #define buffersPtr (&WL_DEVICE->buffers)
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    struct WlSettings *config = &WL_DEVICE->settings;
    struct WlBuffers *buffersPtr = &WL_DEVICE->buffers;
#endif
    struct WlTxFrame *frame = (struct WlTxFrame *)request->data;
    unsigned peer;

    if (((struct WlTxFrame *)request->data)->header.bodyLength > 1508)
        return 5;
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    switch (WL_DEVICE->settings.configuredMode) {
    case 1:
        frame->header.queuedAt = WL_DEVICE->link.maintenanceTicks;
        peer = FindWlPeer(frame->header.destination);
        if (peer == 0xff || WL_DEVICE->settings.peers[peer].state != WL_ACTIVE)
            return 10;
        frame->header.peer = peer;
        if (!(u16)(frame->header.requestedRate & 0xff))
            frame->header.rate = WL_DEVICE->settings.peers[peer].txRate;
        else {
            frame->header.rate = frame->header.requestedRate;
            frame->header.requestedRate = 0;
        }
        SetWlDataLength(frame, link, &WL_DEVICE->settings);
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    /* V3 selects the peer and rate before routing the prepared frame.
     * V3 先确定对端和速率，再按工作模式分配发送队列。 */
    if (config->configuredMode == 1) {
        peer = FindWlPeer(frame->header.destination);
        if (peer == 0xff || GetWlPeerState(peer) != WL_ACTIVE)
            return 10;
    } else {
        peer = link->parentPeer;
    }
    frame->header.peer = peer;
    frame->header.queuedAt = WL_DEVICE->link.maintenanceTicks;
    if (!(frame->header.requestedRate & 0xff))
        frame->header.rate = GetWlPeerRate(peer);
    else {
        frame->header.rate = frame->header.requestedRate;
        frame->header.requestedRate = 0;
    }
    SetWlDataLength(frame, link, config);
    switch (config->configuredMode) {
    case 1:
#endif
        /* The host moves the source to address 3 and transmits as the BSSID.
         * 主机将原来源移到地址 3，以 BSSID 作为发送方。 */
        CopyWlAddress(frame->header.addr3, frame->header.addr2);
        CopyWlAddress(frame->header.addr2, link->bssid);
        if (!peer) {
            QueueWlGroupFrame(&buffersPtr->requests, request);
            if (!(WL_DEVICE->powerSavePeers & ~WL_DEVICE->inactivePeers))
                StartWlGroupTx();
        } else {
            IncrementWlPeerQueue(frame);
            MoveWlMessage(&buffersPtr->requests, &buffersPtr->queues[0], request);
            StartWlTx(0);
        }
        break;
    case 2:
    case 3:
    #if FW_REGION == INTL && FW_INTL_VERSION < 3
        frame->header.queuedAt = WL_DEVICE->link.maintenanceTicks;
        frame->header.peer = link->parentPeer;
        if (!(u16)(frame->header.requestedRate & 0xff))
            frame->header.rate = WL_DEVICE->settings.peers[link->parentPeer].txRate;
        else
            frame->header.rate = frame->header.requestedRate;
        SetWlDataLength(frame, link, &WL_DEVICE->settings);
    #endif

        /* Clients retain the final destination in address 3.
         * 客户端把最终目的地址放在地址 3。 */
        CopyWlAddress(frame->header.addr3, frame->header.destination);
        CopyWlAddress(frame->header.destination, link->bssid);
        IncrementWlPeerQueue(frame);
        MoveWlMessage(&buffersPtr->requests, &buffersPtr->queues[0], request);
        StartWlTx(0);
        break;
    }
    return 0x81;
}

#if FW_REGION == INTL && FW_INTL_VERSION < 3
    #define REPLY_SLOT(i) ((&WL_DEVICE->tx.slots[4])[i])
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    #define REPLY_SLOT(i) ((&tx->slots[4])[i])
#endif

extern const u16 WlMulticastAddress10[3];
void CopyWlAddressTriple(u16 *dst, const u16 *first, const u16 *second, const u16 *third);
void WriteWlTxData(volatile u16 *dst, const u16 *src, u32 bytes);

int WlCommand101(struct DriverMessage *request, struct DriverReply *reply)
{
    struct WlLink *link = &WL_DEVICE->link;
    struct WlSettings *config = &WL_DEVICE->settings;
#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    struct WlTransmit *tx = &WL_DEVICE->tx;
    unsigned options = WL_DEVICE->rxOptions;
#endif
    const struct WlReplyRequest *body = (const struct WlReplyRequest *)request;
    unsigned i = 1;
    volatile u16 *frame;

    reply->words = 1;

#if FW_REGION == INTL && FW_INTL_VERSION < 3
    if (WL_DEVICE->settings.configuredMode != 2)
        return 11;
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    if (config->configuredMode != 2)
        return 11;
#endif

    if (body->length > WL_POLL_MAX_DATA)
        return 5;
    /* Use the first free reply slot, preferring 4 over 5.
     * 优先占用应答槽 4，其次为槽 5。 */
    if (!REPLY_SLOT(0).active)
        i = 0;
    if (REPLY_SLOT(i).active)
        return 8;
    if (WL_REPLY1 & 0x8000)
        return 8;

    frame = REPLY_SLOT(i).frame;
    frame[0] = 0;
    frame[2] = 0;
    frame[4] = 20;
    frame[5] = body->length + 30;
    frame[6] = 0x118;
    CopyWlAddressTriple((u16 *)(frame + 8), link->bssid, config->address, WlMulticastAddress10);
    frame[18] = body->header;
    if (body->length)
        WriteWlTxData(frame + 19, body->data, body->length);
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    if (WL_DEVICE->rxOptions & 4) {
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    if (options & 4) {
#endif
        volatile u16 *guard = (volatile u16 *)(((u32)(frame + 18) + (body->length + 2) + 3) & ~3);
        guard[0] = 0xb6b8;
        guard[1] = 0x1d46;
    }
    REPLY_SLOT(i).active = 1;
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    WL_TX_FIELD(u16, 4, i * sizeof(struct WlTxSlot), starts)++;
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    REPLY_SLOT(i).starts++;
#endif
    WL_REPLY1 = 0x8000 | (((u32)frame & 0x3fff) >> 1);
    return 0;
}
