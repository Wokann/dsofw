#include "wl_service_calls.h"
#include "wl_elements.h"

void StartWlTx(int channel);

void ReceiveWlDeauthentication(struct WlRxFrame *frame)
{
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    unsigned peer = frame->peer;

    switch (WL_DEVICE->link.mode) {
    case 1: {
        if (WL_DEVICE->settings.peers[peer].state > (unsigned)WL_READY) {
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    struct WlLink *link = &WL_DEVICE->link;
    unsigned peer = frame->peer;

    switch (link->mode) {
    case 1: {
        unsigned state = GetWlPeerState(peer);
        if (state > (unsigned)WL_READY) {
#endif
            ChangeWlPeerState((u16)(int)peer, WL_READY);
            ReportWlDeauthentication(frame->rx.mac.addr2, *(const u16 *)frame->rx.data);
            CancelWlPeerTx(peer);
        }
        break;
    }
    case 2:
    case 3:
    #if FW_REGION == INTL && FW_INTL_VERSION < 3
        if (WL_DEVICE->link.state > (unsigned)WL_READY
            && frame->rx.mac.addr2[2] == WL_DEVICE->link.parentAddress[2]
            && frame->rx.mac.addr2[1] == WL_DEVICE->link.parentAddress[1]
            && frame->rx.mac.addr2[0] == WL_DEVICE->link.parentAddress[0]) {
            ChangeWlState(WL_READY);
            ClearWlAssociationId();
            ReportWlDeauthentication(frame->rx.mac.addr2, *(const u16 *)frame->rx.data);
        }
    #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
        if (link->state > (unsigned)WL_READY
            && WlAddressesEqual(frame->rx.mac.addr2, link->parentAddress)) {
            ChangeWlState(WL_READY);
            ClearWlAssociationId();
            ReportWlDeauthentication(frame->rx.mac.addr2, *(const u16 *)frame->rx.data);
        }
    #endif

        break;
    }
}

void ReceiveWlPsPoll(struct WlRxFrame *frame)
{
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    unsigned peer = frame->peer;

    if (WL_DEVICE->settings.peers[peer].state == WL_ACTIVE) {
        WL_DEVICE->txAllowedPeers |= 1 << peer;
        if (WL_DEVICE->buffers.queues[1].count)
            StartWlTx(1);
        if (WL_DEVICE->buffers.queues[0].count)
            StartWlTx(0);
    }
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    struct WlBuffers *buffers = &WL_DEVICE->buffers;
    unsigned peer = frame->peer;

    if (GetWlPeerState(peer) == WL_ACTIVE) {
        ResumeWlPeerTx(peer);
        if (buffers->queues[1].count)
            StartWlTx(1);
        if (buffers->queues[0].count)
            StartWlTx(0);
    }
#endif
}

void IgnoreWlCfEnd(struct WlRxFrame *frame)
{
    (void)frame;
}
