#include "wl_service_calls.h"
#include "wl_fragment.h"

void StartWlTx(int channel);
void ChangeWlState(u16 state);
void ClearWlAssociationId(void);
void ChangeWlPeerState(unsigned peer, unsigned state);
int ReportWlAuthentication(const u16 *address, u16 algorithm);
int ReportWlAssociation(const u16 *address, u16 associationId, const u8 *ssid);
int ReportWlReassociation(const u16 *address, u16 associationId, const u8 *ssid);
void FinishWlManagement(void);

void FinishWlManagementTx(struct WlTxFrame *frame, int resume)
{
    unsigned type;

#if FW_REGION == INTL && FW_INTL_VERSION < 3
    u32 *counters = WL_DEVICE->counters;
    unsigned peer = frame->header.peer;
    unsigned i;

    if (!(frame->header.status & 2)) {
        counters[WL_TX_SUCCESS]++;
        if (frame->header.destination[0] & 1)
            counters[WL_TX_GROUP_COUNT]++;
        else
            counters[WL_TX_UNICAST_COUNT]++;
        if (((WL_DEVICE->powerSavePeers >> peer) & 1) && !(frame->header.control & 0x2000) &&
            WL_DEVICE->settings.peers[peer].state == WL_ACTIVE)
            WL_DEVICE->txAllowedPeers &= ~(1 << peer);
    } else {
        counters[WL_TX_FAILURE]++;
    }
    if (((struct WlMacHeader *)&frame->header.control)->control.bits.protectedFrame)
        counters[WL_TX_PROTECTED_COUNT]++;
    counters[WL_TX_RETRIES] += (u16)(frame->header.retries >> 8);
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    struct WlLink *link = &WL_DEVICE->link;
    struct WlMlmeWork *mlme = &WL_DEVICE->management.mlme;
    volatile u32 *counters = WL_DEVICE->counters;
    struct WlQueue *queue = &WL_DEVICE->buffers.queues[1];
    unsigned peer = frame->header.peer;
    unsigned i;

    if (!(frame->header.status & 2)) {
        counters[WL_TX_SUCCESS] = counters[WL_TX_SUCCESS] + 1;
        if (frame->header.destination[0] & 1)
            counters[WL_TX_GROUP_COUNT] = counters[WL_TX_GROUP_COUNT] + 1;
        else
            counters[WL_TX_UNICAST_COUNT] = counters[WL_TX_UNICAST_COUNT] + 1;
        if (IsWlPeerPowerSaving(peer) && !(frame->header.control & 0x2000))
            SuspendWlPeerTx(peer);
    } else {
        counters[WL_TX_FAILURE] = counters[WL_TX_FAILURE] + 1;
    }
    if (((struct WlMacHeader *)&frame->header.control)->control.bits.protectedFrame)
        counters[WL_TX_PROTECTED_COUNT] = counters[WL_TX_PROTECTED_COUNT] + 1;
    counters[WL_TX_RETRIES] = counters[WL_TX_RETRIES] + (frame->header.retries & 255);
#endif

    /* Complete the local state change when the response has been sent.
     * 应答发送完成后才更新本地连接状态。 */
    type = frame->header.control & 0xfc;
    switch (type) {
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    case 0x00:
    case 0x20:
        break;
#endif
    case 0xb0:
        if (!(frame->header.status & 2)) {
            if (!frame->body.auth.algorithm && frame->body.auth.sequence == 2 && !frame->body.auth.status) {
                ChangeWlPeerState((u16)(int)peer, WL_AUTHENTICATED);
                ReportWlAuthentication(frame->header.destination, frame->body.auth.algorithm);
            } else if (frame->body.auth.algorithm == 1 && frame->body.auth.sequence == 4 && !frame->body.auth.status) {
                ChangeWlPeerState((u16)(int)peer, WL_AUTHENTICATED);
                ReportWlAuthentication(frame->header.destination, frame->body.auth.algorithm);
            }
        }
        break;
    case 0x10:
    case 0x30:
        if (!(frame->header.status & 2)) {
            if (!frame->body.association.status) {
                ChangeWlPeerState((u16)(int)peer, WL_ACTIVE);
                if (type == 0x10)
                    ReportWlAssociation(frame->header.destination, frame->body.association.id,
                                        (const u8 *)&frame->header.control + frame->header.length);
                else
                    ReportWlReassociation(frame->header.destination, frame->body.association.id,
                                          (const u8 *)&frame->header.control + frame->header.length);
            }
        } else {
            ReleaseWlAssociation((u16)(int)peer);
        }
        break;
    case 0xa0:
    #if FW_REGION == INTL && FW_INTL_VERSION < 3
        if (WL_DEVICE->link.mode == 1) {
            if (peer) {
                if (WL_DEVICE->settings.peers[peer].state > (unsigned)WL_AUTHENTICATED)
                    ChangeWlPeerState((u16)(int)peer, WL_AUTHENTICATED);
            } else if (frame->header.destination[0] & 1) {
                for (i = 1; i < WL_DEVICE->settings.peerLimit; i++) {
                    if (WL_DEVICE->settings.peers[i].state > (unsigned)WL_AUTHENTICATED)
    #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
        if (link->mode == 1) {
            if (peer) {
                if (GetWlPeerState(peer) > (unsigned)WL_AUTHENTICATED)
                    ChangeWlPeerState((u16)(int)peer, WL_AUTHENTICATED);
            } else if (frame->header.destination[0] & 1) {
                for (i = 1; i < WL_DEVICE->settings.peerLimit; i++) {
                    if (GetWlPeerState(i) > (unsigned)WL_AUTHENTICATED)
    #endif
                        ChangeWlPeerState((u16)(int)i, WL_AUTHENTICATED);
                }
            }
    #if FW_REGION == INTL && FW_INTL_VERSION < 3
        } else if (WL_DEVICE->link.state > (unsigned)WL_AUTHENTICATED) {
            ChangeWlState(WL_AUTHENTICATED);
            ClearWlAssociationId();
        }
        if (WL_DEVICE->management.mlme.state == 0x71) {
            WL_DEVICE->management.mlme.reply->result = 0;
            WL_DEVICE->management.mlme.state = 0;
    #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
        } else if (link->state > (unsigned)WL_AUTHENTICATED) {
            ChangeWlState(WL_AUTHENTICATED);
            ClearWlAssociationId();
        }
        if (mlme->state == 0x71) {
            mlme->reply->result = 0;
            mlme->state = 0;
    #endif

            FinishWlManagement();
        }
        break;
    case 0xc0:
    #if FW_REGION == INTL && FW_INTL_VERSION < 3
        if (WL_DEVICE->link.mode == 1) {
            if (peer) {
                if (WL_DEVICE->settings.peers[peer].state > (unsigned)WL_READY)
                    ChangeWlPeerState((u16)(int)peer, WL_READY);
            } else if (frame->header.destination[0] & 1) {
                for (i = 1; i < WL_DEVICE->settings.peerLimit; i++) {
                    if (WL_DEVICE->settings.peers[i].state > (unsigned)WL_READY)
    #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
        if (link->mode == 1) {
            if (peer) {
                if (GetWlPeerState(peer) > (unsigned)WL_READY)
                    ChangeWlPeerState((u16)(int)peer, WL_READY);
            } else if (frame->header.destination[0] & 1) {
                for (i = 1; i < WL_DEVICE->settings.peerLimit; i++) {
                    if (GetWlPeerState(i) > (unsigned)WL_READY)
    #endif
                        ChangeWlPeerState((u16)(int)i, WL_READY);
                }
            }
    #if FW_REGION == INTL && FW_INTL_VERSION < 3
        } else if (WL_DEVICE->link.state > (unsigned)WL_READY) {
            ChangeWlState(WL_READY);
            ClearWlAssociationId();
        }
        if (WL_DEVICE->management.mlme.state == 0x41) {
            WL_DEVICE->management.mlme.reply->result = 0;
            WL_DEVICE->management.mlme.state = 0;
    #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
        } else if (link->state > (unsigned)WL_READY) {
            ChangeWlState(WL_READY);
            ClearWlAssociationId();
        }
        if (mlme->state == 0x41) {
            mlme->reply->result = 0;
            mlme->state = 0;
    #endif

            FinishWlManagement();
        }
        break;
    }
    DecrementWlPeerQueue(frame);

#if FW_REGION == INTL && FW_INTL_VERSION < 3
    FreeWlMessage(&WL_DEVICE->buffers.queues[1], (struct DriverMessage *)frame - 1);
    WL_DEVICE->tx.slots[1].active = 0;
    if (resume && WL_DEVICE->buffers.queues[1].count)
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    FreeWlMessage(queue, (struct DriverMessage *)frame - 1);
    WL_DEVICE->tx.slots[1].active = 0;
    if (resume && queue->count)
#endif
        StartWlTx(1);
}
