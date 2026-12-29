#include "wl_service_calls.h"
#include "wl_task_call.h"
#include "wl_fragment.h"

void CopyWlAddress(u16 *dst, const u16 *src);
int SetWlPowerState(unsigned state);
struct WlTxFrame *BuildWlDisassociation(const u16 *address, u16 reason);
struct WlTxFrame *BuildWlDeauthentication(const u16 *address, u16 reason);
int WlDataFragmentCount(int value, int divisor);

void ReceiveWlData(void)
{
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    #define RX_LINK (WL_DEVICE->link)
    #define RX_BUFFERS (WL_DEVICE->buffers)
    #define RX_PEER_STATE(i) (WL_DEVICE->settings.peers[i].state)
    #define RX_SEQUENCE(i) (WL_DEVICE->settings.peers[i].lastSequence)
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    struct WlLink *link = &WL_DEVICE->link;
    struct WlBuffers *buffers = &WL_DEVICE->buffers;
#define RX_LINK (*link)
#define RX_BUFFERS (*buffers)
#define RX_PEER_STATE(i) GetWlPeerState(i)
#define RX_SEQUENCE(i) GetWlPeerSequence(i)
#endif
    struct WlRxFrame *frame;
    u32 *counters;
    struct DriverMessage *message;
    unsigned peer;
    volatile u32 *fragments;
    int release;

    counters = WL_DEVICE->counters;
    message = RX_BUFFERS.queues[WL_RX_DATA].first;

    if (message == NO_MESSAGE)
        return;
    if (RX_LINK.state != WL_ACTIVE) {
        FreeWlMessage(&RX_BUFFERS.queues[WL_RX_DATA], message);
        return;
    }
    frame = (struct WlRxFrame *)message->data;
    if (frame->rx.mac.control.bits.toDs) {
        if (frame->rx.mac.addr3[0] & 1)
            counters[WL_RX_GROUP_COUNT]++;
        else
            counters[WL_RX_UNICAST_COUNT]++;
    } else {
        if (frame->rx.mac.addr1[0] & 1)
            counters[WL_RX_GROUP_COUNT]++;
        else
            counters[WL_RX_UNICAST_COUNT]++;
    }
    fragments = &counters[WL_RX_FRAGMENT_COUNT];
    *fragments = (WlDataFragmentCount(frame->rx.flags & 0xf0, 16) - 1) + *fragments;
    release = 1;
    /* Normalize the destination on the parent and the source on the child.
     * 父机还原目的地址，子机还原源地址。 */
    switch (RX_LINK.mode) {
    case 1:
        if (frame->rx.mac.control.value & 1)
            break;
        peer = FindWlPeer(frame->rx.mac.addr2);
        if (peer == 0xff || RX_PEER_STATE(peer) != WL_ACTIVE) {
            struct WlTxFrame *response;

            if (RX_PEER_STATE(peer) == 0x30)
                response = BuildWlDisassociation(frame->rx.mac.addr2, 7);
            else
                response = BuildWlDeauthentication(frame->rx.mac.addr2, 7);
            if (response)
                QueueWlManagementFrame(response);
            break;
        }
        SetWlPeerPowerSave((u16)peer, frame->rx.mac.control.bits.powerSave);
        if (frame->rx.mac.sequence.value == RX_SEQUENCE(peer)) {
            counters[WL_RX_DUPLICATE_COUNT]++;
            break;
        }
        CopyWlAddress(frame->rx.mac.addr1, frame->rx.mac.addr3);
        release = 0;
        break;
    case 2:
    case 3:
        if (frame->rx.mac.control.value & 1)
            break;
        if (RX_LINK.powerSave && !(frame->rx.mac.control.value & 0x2000)) {
            if (frame->rx.mac.addr1[0] & 1)
                RX_LINK.pendingTraffic &= ~1;
        #if FW_REGION == INTL && FW_INTL_VERSION < 3
            else
                WL_DEVICE->link.pendingTraffic = 0;
            if (!WL_DEVICE->link.pendingTraffic && !WL_DEVICE->settings.peers[WL_DEVICE->link.parentPeer].queued)
        #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
            else if (RX_LINK.mode != 3)
                RX_LINK.pendingTraffic &= ~2;
            if (!RX_LINK.pendingTraffic && !RX_BUFFERS.queues[0].count && !RX_BUFFERS.queues[1].count)
        #endif
                SetWlPowerState(1);
        }
        peer = RX_LINK.parentPeer;
        if (frame->rx.mac.sequence.value == RX_SEQUENCE(peer)) {
            counters[WL_RX_DUPLICATE_COUNT]++;
            break;
        }
        CopyWlAddress(frame->rx.mac.addr2, frame->rx.mac.addr3);
        release = 0;
        break;
    }
    if (!release) {
        frame->peer = peer;
        SetWlPeerSignal((u16)peer, (u16)(frame->rx.signal & 0xff));

    #if FW_REGION == INTL && FW_INTL_VERSION < 3
        WL_DEVICE->settings.peers[peer].lastSequence = frame->rx.mac.sequence.value;
        WL_DEVICE->settings.peers[peer].lifetime = WL_DEVICE->settings.peers[peer].lifetimeLimit;
    #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
        SetWlPeerSequence(peer, frame->rx.mac.sequence.value);
        RefreshWlPeerLifetime(peer);
    #endif

        frame->bodyLength = frame->rx.length - WL_MAC_HEADER;
        message->operation = 0x180;
        message->words = (frame->bodyLength + sizeof(*frame) + 1) >> 1;
        SendWlReply(&RX_BUFFERS.queues[WL_RX_DATA], message);
    } else {
        FreeWlMessage(&RX_BUFFERS.queues[WL_RX_DATA], message);
    }
    if (RX_BUFFERS.queues[WL_RX_DATA].count)
        ScheduleWlTask(2, 6);
}
#undef RX_LINK
#undef RX_BUFFERS
#undef RX_PEER_STATE
#undef RX_SEQUENCE
