#include "wl_service_calls.h"
#include "wl_elements.h"

void ReceiveWlDisassociation(struct WlRxFrame *frame)
{
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    unsigned peer = frame->peer;
    struct WlTxFrame *reply;

    switch (WL_DEVICE->link.mode) {
    case 1: {
        if (WL_DEVICE->settings.peers[peer].state == WL_ACTIVE) {
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    struct WlLink *link = &WL_DEVICE->link;
    unsigned peer = frame->peer;
    struct WlTxFrame *reply;

    switch (link->mode) {
    case 1: {
        unsigned state = GetWlPeerState(peer);
        if (state == WL_ACTIVE) {
#endif
            ChangeWlPeerState((u16)(int)peer, WL_AUTHENTICATED);
            ReportWlDisassociation(frame->rx.mac.addr2, *(const u16 *)frame->rx.data);
            CancelWlPeerTx(peer);
        } else {
        #if FW_REGION == INTL && FW_INTL_VERSION < 3
            if (WL_DEVICE->settings.peers[peer].state == WL_AUTHENTICATED)
        #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
            if (state == WL_AUTHENTICATED)
        #endif
                reply = BuildWlDisassociation(frame->rx.mac.addr2, 7);
            else
                reply = BuildWlDeauthentication(frame->rx.mac.addr2, 7);
            if (reply)
                QueueWlManagementFrame(reply);
        }
        break;
    }
    case 2:
    case 3:
    #if FW_REGION == INTL && FW_INTL_VERSION < 3
        if (WL_DEVICE->link.state == WL_ACTIVE
            && frame->rx.mac.addr2[2] == WL_DEVICE->link.parentAddress[2]
            && frame->rx.mac.addr2[1] == WL_DEVICE->link.parentAddress[1]
            && frame->rx.mac.addr2[0] == WL_DEVICE->link.parentAddress[0]) {
            ChangeWlState(WL_AUTHENTICATED);
            ClearWlAssociationId();
            ReportWlDisassociation(frame->rx.mac.addr2, *(const u16 *)frame->rx.data);
        }
    #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
        if (link->state == WL_ACTIVE
            && WlAddressesEqual(frame->rx.mac.addr2, link->parentAddress)) {
            ChangeWlState(WL_AUTHENTICATED);
            ClearWlAssociationId();
            ReportWlDisassociation(frame->rx.mac.addr2, *(const u16 *)frame->rx.data);
        }
    #endif

        break;
    }
}
