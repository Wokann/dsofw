#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    #define ReceiveWlFrame118 HandleWlFrame118
    #define ReceiveWlFrame218 HandleWlFrame218
#endif

#include "wl_service_calls.h"
#include "wl_elements.h"
#include "wl_irq.h"
#include "radio_frame.h"

#define RADIO_WORD(field) ((u32)&((struct RadioFrame *)0)->field / sizeof(u16))

#if FW_REGION == INTL && FW_INTL_VERSION < 3
static inline unsigned SameAddress(const u16 *a, const u16 *b)
{
    return a[2] == b[2] && a[1] == b[1] && a[0] == b[0];
}
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
#define SameAddress WlAddressesEqual
#endif

void CopyWlChildFrame(const void *src, void *dst, u32 bytes);

void ReceiveWlFrame118(struct WlRxFrame *frame)
{
    struct WlTransmit *tx = &WL_DEVICE->tx;
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    struct ParentBatch *batch = &WL_DEVICE->tx.reply->batch;
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    struct ParentBatch *batch = &tx->reply->batch;
#endif
    struct ChildFrame *record;
    unsigned peer;
    u16 mask;

    if (!tx->slots[3].active)
        return;

#if FW_REGION == INTL && FW_INTL_VERSION < 3
    if (frame->rx.mac.addr1[2] != WL_DEVICE->link.bssid[2] ||
        frame->rx.mac.addr1[1] != WL_DEVICE->link.bssid[1] ||
        frame->rx.mac.addr1[0] != WL_DEVICE->link.bssid[0])
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    if (!WlAddressesEqual(frame->rx.mac.addr1, WL_DEVICE->link.bssid))
#endif
        return;
    if (frame->rx.length - WL_MAC_HEADER > batch->stride - 8)
        return;
    peer = FindWlPeer(frame->rx.mac.addr2);
    if (peer == 0xff || !peer)
        return;
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    if (WL_DEVICE->settings.peers[peer].state != WL_ACTIVE) {
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    if (GetWlPeerState(peer) != WL_ACTIVE) {
#endif
        struct WlTxFrame *reply = BuildWlDeauthentication(frame->rx.mac.addr2, 7);
        if (reply)
            QueueWlManagementFrame(reply);
        return;
    }
    SetWlPeerPowerSave((u16)peer, frame->rx.mac.control.bits.powerSave);

#if FW_REGION == INTL && FW_INTL_VERSION < 3
    WL_DEVICE->settings.peers[peer].lifetime = WL_DEVICE->settings.peers[peer].lifetimeLimit;
    mask = 1 << WL_DEVICE->settings.peers[peer].associationId;
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    RefreshWlPeerLifetime(peer);
    mask = 1 << GetWlPeerAssociationId(peer);
#endif

    if (mask & tx->receivedMask)
        return;
    if (!(mask & tx->replyMask))
        return;
    tx->receivedMask |= mask;
    /* Clear only the first accepted reply for each selected child.
     * 每个选中的子机仅在首次收到有效应答时清除失败位。 */
    batch->failed &= ~mask;
    record = (struct ChildFrame *)batch->frames;
    /* Skip one record per lower selected ID, including children still missing.
     * 每个较小的目标 ID 占一条记录，尚未应答的子机也占位。 */
    for (mask >>= 1; mask != 1; mask >>= 1) {
        if (mask & tx->replyMask)
            record = (struct ChildFrame *)((u8 *)record + batch->stride);
    }
    record->size = frame->rx.length - WL_MAC_HEADER;

#if FW_REGION == INTL && FW_INTL_VERSION < 3
    WriteWlByte(&record->quality.bytes.signal, (u16)(frame->rx.signal & 0xff));
    WriteWlByte(&record->quality.bytes.info, (u16)(frame->rx.info & 0xff));
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    WriteWlByte(&record->quality.bytes.signal, (unsigned)(frame->rx.signal & 0xff));
    WriteWlByte(&record->quality.bytes.info, (unsigned)(frame->rx.info & 0xff));
#endif

    if (record->size)
        CopyWlChildFrame(frame->rx.data, &record->header, record->size + 1);
}

int ReceiveWlFrame218(struct WlRxFrame *frame)
{
    struct WlLink *link = &WL_DEVICE->link;
    struct DriverMessage *message;

    if (WL_DEVICE->link.state != WL_ACTIVE)
        return 1;
    if (!SameAddress(frame->rx.mac.addr2, link->bssid) ||
        !SameAddress(frame->rx.mac.addr3, link->parentAddress))
        return 1;
    frame->bodyLength = frame->rx.length - 28;
    message = (struct DriverMessage *)frame - 1;
    message->operation = 0x185;
    message->words = 24;
    message->data[RADIO_WORD(flags)] |=
        ((WL_REPLY1 & 0x8000) >> 3) | (WL_DEVICE->rx.pollFlags | ((WL_REPLY2 & 0x8000) >> 4));
    SendWlReply(&WL_DEVICE->buffers.events, message);
    return 0;
}
