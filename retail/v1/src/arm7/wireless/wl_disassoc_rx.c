#include "wl_service_calls.h"
#include "wl_elements.h"

void ReceiveWlDisassociation(struct WlRxFrame *frame)
{
    unsigned peer = frame->peer;
    struct WlTxFrame *reply;

    switch (WL_DEVICE->link.mode) {
    case 1: {
        if (WL_DEVICE->settings.peers[peer].state == WL_ACTIVE) {
            ChangeWlPeerState((u16)(int)peer, WL_AUTHENTICATED);
            ReportWlDisassociation(frame->rx.mac.addr2, *(const u16 *)frame->rx.data);
            CancelWlPeerTx(peer);
        } else {
            if (WL_DEVICE->settings.peers[peer].state == WL_AUTHENTICATED)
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
        if (WL_DEVICE->link.state == WL_ACTIVE
            && frame->rx.mac.addr2[2] == WL_DEVICE->link.parentAddress[2]
            && frame->rx.mac.addr2[1] == WL_DEVICE->link.parentAddress[1]
            && frame->rx.mac.addr2[0] == WL_DEVICE->link.parentAddress[0]) {
            ChangeWlState(WL_AUTHENTICATED);
            ClearWlAssociationId();
            ReportWlDisassociation(frame->rx.mac.addr2, *(const u16 *)frame->rx.data);
        }

        break;
    }
}
