#include "wl_service_calls.h"
#include "wl_task_call.h"
#include "wl_elements.h"

#if FW_REGION == INTL && FW_INTL_VERSION < 3
    #define PEER_STATE(i) (WL_DEVICE->settings.peers[i].state)
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
#define PEER_STATE(i) GetWlPeerState(i)
#endif

void ClearWlAssociationElements(u32 value, void *dest, unsigned size);
struct WlTxFrame *BuildWlAssociationResponse(unsigned peer, unsigned status, const u8 *ssid);

void ReceiveWlAssociationRequest(struct WlRxFrame *frame)
{
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    #define REQUEST_SETTINGS (WL_DEVICE->settings)
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    struct WlSettings *settings = &WL_DEVICE->settings;
#define REQUEST_SETTINGS (*settings)
#endif
    u16 length = frame->bodyLength;
    const struct WlAssociationRequest *request = (const struct WlAssociationRequest *)frame->rx.data;
    unsigned peer;
    unsigned status;
    struct WlElements elements;
    struct WlTxFrame *reply;

    if (length <= sizeof(*request) || WL_DEVICE->link.mode != 1)
        return;
    peer = frame->peer;
    if (!peer || PEER_STATE(peer) < (unsigned)WL_AUTHENTICATED) {
        reply = BuildWlDeauthentication(frame->rx.mac.addr2, 6);
        if (reply)
            QueueWlManagementFrame(reply);
        return;
    }
    if (PEER_STATE(peer) == WL_ACTIVE) {
        ChangeWlPeerState(peer, WL_AUTHENTICATED);
        ReportWlDisassociation(frame->rx.mac.addr2, 1);
    }
    {
        volatile u32 zero = 0;
        ClearWlAssociationElements(zero, &elements, sizeof(elements));
    }
    elements.start = request->elements;
    elements.length = length - sizeof(*request);
    ParseWlElements(&elements);
    /* Reject incompatible capabilities before checking the SSID and rates.
     * 先检查能力字段，再判断网络名称与速率是否匹配。 */
    if ((request->capability.value & 0xffc2)
        || !request->capability.bits.ess
        || (!REQUEST_SETTINGS.privacyMode && request->capability.bits.privacy == 1)
        || (REQUEST_SETTINGS.privacyMode && !request->capability.bits.privacy)
        || (REQUEST_SETTINGS.shortPreamble == 1 && !request->capability.bits.shortPreamble)) {
        status = 10;
    } else {
    #if FW_REGION == INTL && FW_INTL_VERSION < 3
        WL_DEVICE->settings.peers[peer].capability = request->capability.value;
    #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
        SetWlPeerCapability(peer, request->capability.value);
    #endif
        if (!(elements.matches & WL_MATCH_SSID)) {
            status = 1;
        } else if (!(elements.matches & WL_MATCH_RATES)) {
            status = 18;
        } else {
        #if FW_REGION == INTL && FW_INTL_VERSION < 3
            WL_DEVICE->settings.peers[peer].supportedRates = elements.rates.supported;
        #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
            SetWlPeerRates(peer, elements.rates.supported);
        #endif
            status = 0;
        }
    }
    reply = BuildWlAssociationResponse(peer, status, elements.ssid);
    if (reply)
        QueueWlManagementFrame(reply);
}
#undef PEER_STATE
#undef REQUEST_SETTINGS

void ReceiveWlAssociationResponse(struct WlRxFrame *frame)
{
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    #define RESPONSE_LINK (WL_DEVICE->link)
    #define RESPONSE_MLME (WL_DEVICE->management.mlme)
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    struct WlLink *link = &WL_DEVICE->link;
    struct WlMlmeWork *mlme = &WL_DEVICE->management.mlme;
#define RESPONSE_LINK (*link)
#define RESPONSE_MLME (*mlme)
#endif
    const struct WlAssociationResponse *response = (const struct WlAssociationResponse *)frame->rx.data;

    if (RESPONSE_LINK.mode != 2 && RESPONSE_LINK.mode != 3)
        return;
    if (RESPONSE_MLME.state != 0x51)
        return;

#if FW_REGION == INTL && FW_INTL_VERSION < 3
    if (RESPONSE_MLME.request->data[2] != frame->rx.mac.addr2[2]
        || RESPONSE_MLME.request->data[1] != frame->rx.mac.addr2[1]
        || RESPONSE_MLME.request->data[0] != frame->rx.mac.addr2[0])
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    if (!WlAddressesEqual(mlme->request->data, frame->rx.mac.addr2))
#endif
        return;
    CancelWlTimeout();
    if (response->status == 0) {
        SetWlAssociationId((u16)(response->id & 0xfff));
        BuildWlPsPoll(RESPONSE_LINK.associationId);
        CopyWlAddress(RESPONSE_LINK.parentAddress, frame->rx.mac.addr2);
        RESPONSE_LINK.parentPeer = FindWlPeer(frame->rx.mac.addr2);
        ChangeWlPeerState(RESPONSE_LINK.parentPeer, WL_ACTIVE);
    }
    if (response->status == 0) {
        RESPONSE_MLME.reply->result = 0;
        RESPONSE_MLME.reply->data[0] = 0;
        ChangeWlState(WL_ACTIVE);
    } else {
        RESPONSE_MLME.reply->result = 12;
        RESPONSE_MLME.reply->data[0] = response->status;
    }
    RESPONSE_MLME.reply->data[1] = RESPONSE_LINK.associationId;
    RESPONSE_MLME.state = 0x53;
    ScheduleWlTask(2, 3);
}
#undef RESPONSE_LINK
#undef RESPONSE_MLME
