#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    #define ReceiveWlBeacon HandleWlBeacon
#endif

#include "wl_service_calls.h"
#include "wl_task_call.h"
#include "wl_elements.h"

int WlManagementFragmentCount(int value, int divisor);
void ReceiveWlBeacon(struct WlRxFrame *frame);
void ReceiveWlPsPoll(struct WlRxFrame *frame);
void IgnoreWlCfEnd(struct WlRxFrame *frame);
void ReceiveWlProbeRequest(struct WlRxFrame *frame);
void ReceiveWlAssociationRequest(struct WlRxFrame *frame);
void ReceiveWlReassociationRequest(struct WlRxFrame *frame);
void ReceiveWlDisassociation(struct WlRxFrame *frame);
void ReceiveWlDeauthentication(struct WlRxFrame *frame);
void ReceiveWlAssociationResponse(struct WlRxFrame *frame);
void ReceiveWlReassociationResponse(struct WlRxFrame *frame);

void ReceiveWlManagement(void)
{
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    unsigned peer;
    u32 *counters = WL_DEVICE->counters;
    struct DriverMessage *message = WL_DEVICE->buffers.queues[WL_RX_MANAGEMENT].first;
    struct WlRxFrame *frame;
    struct WlMacHeader *mac;
    volatile u32 *fragments;
#define RX_BUFFERS (WL_DEVICE->buffers)
#define RX_MODE WL_DEVICE->link.mode
#define FRAME_TYPE mac->control.bits.type
#define FRAME_SUBTYPE mac->control.bits.subtype
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    struct WlBuffers *buffers = &WL_DEVICE->buffers;
    u32 *counters = WL_DEVICE->counters;
    unsigned mode = WL_DEVICE->link.mode;
    struct DriverMessage *message = buffers->queues[WL_RX_MANAGEMENT].first;
    struct WlRxFrame *frame;
    struct WlMacHeader *mac;
    volatile u32 *fragments;
    unsigned type, subtype, peer;
#define RX_BUFFERS (*buffers)
#define RX_MODE mode
#define FRAME_TYPE type
#define FRAME_SUBTYPE subtype
#endif

    if (message == NO_MESSAGE)
        return;
    frame = (struct WlRxFrame *)message->data;
    mac = &frame->rx.mac;
    if (frame->rx.mac.addr1[0] & 1)
        counters[WL_RX_GROUP_COUNT]++;
    else
        counters[WL_RX_UNICAST_COUNT]++;
    fragments = &counters[WL_RX_FRAGMENT_COUNT];
    *fragments = (WlManagementFragmentCount(frame->rx.flags & 0xf0, 16) - 1) + *fragments;
#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    type = mac->control.bits.type;
    subtype = mac->control.bits.subtype;
#endif
    peer = GetOrCreateWlPeer(mac->addr2);
    frame->peer = peer;
    do {
        /* With no peer slot, only the parent answers selected requests.
         * 对端表已满时仅父机响应部分请求。 */
        if (peer == 0xff) {
            frame->peer = 0;
            if (RX_MODE == 1 && FRAME_TYPE == 0) {
                switch (FRAME_SUBTYPE) {
                case 11:
                    ReceiveWlAuthentication(frame);
                    break;
                case 4:
                    ReceiveWlProbeRequest(frame);
                    break;
                case 0:
                    ReceiveWlAssociationRequest(frame);
                    break;
                }
            }
            break;
        }
        SetWlPeerSignal((u16)peer, (u16)(frame->rx.signal & 0xff));

    #if FW_REGION == INTL && FW_INTL_VERSION < 3
        if (mac->control.bits.type == 0
            && frame->rx.mac.sequence.value == WL_DEVICE->settings.peers[peer].lastSequence) {
            counters[WL_RX_DUPLICATE_COUNT]++;
            break;
        }
    #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
        if (FRAME_TYPE == 0) {
            unsigned sequence = frame->rx.mac.sequence.value;
            if (sequence == GetWlPeerSequence(peer)) {
                counters[WL_RX_DUPLICATE_COUNT]++;
                break;
            }
            SetWlPeerSequence(peer, sequence);
        }
    #endif

        switch (RX_MODE) {
        case 1:
            SetWlPeerPowerSave((u16)(int)peer, mac->control.bits.powerSave);
            if (FRAME_TYPE == 0) {
            #if FW_REGION == INTL && FW_INTL_VERSION < 3
                WL_DEVICE->settings.peers[peer].lastSequence = mac->sequence.value;
            #endif
                switch (FRAME_SUBTYPE) {
                case 8:
                    ReceiveWlBeacon(frame);
                    break;
                case 0:
                    ReceiveWlAssociationRequest(frame);
                    break;
                case 2:
                    ReceiveWlReassociationRequest(frame);
                    break;
                case 4:
                    ReceiveWlProbeRequest(frame);
                    break;
                case 5:
                    ReceiveWlProbeResponse(frame, 0);
                    break;
                case 10:
                    ReceiveWlDisassociation(frame);
                    break;
                case 11:
                    ReceiveWlAuthentication(frame);
                    break;
                case 12:
                    ReceiveWlDeauthentication(frame);
                    break;
                }
            } else if (FRAME_TYPE == 1 && FRAME_SUBTYPE == 10) {
                ReceiveWlPsPoll(frame);
            }
            break;
        case 2:
        case 3:
        #if FW_REGION == INTL && FW_INTL_VERSION < 3
            WL_DEVICE->settings.peers[peer].lastSequence = mac->sequence.value;
        #endif
            if (FRAME_TYPE == 0) {
                switch (FRAME_SUBTYPE) {
                case 8:
                    ReceiveWlBeacon(frame);
                    break;
                case 1:
                    ReceiveWlAssociationResponse(frame);
                    break;
                case 3:
                    ReceiveWlReassociationResponse(frame);
                    break;
                case 5:
                    ReceiveWlProbeResponse(frame, 0);
                    break;
                case 10:
                    ReceiveWlDisassociation(frame);
                    break;
                case 11:
                    ReceiveWlAuthentication(frame);
                    break;
                case 12:
                    ReceiveWlDeauthentication(frame);
                    break;
                }
            } else if (FRAME_TYPE == 1) {
                switch (FRAME_SUBTYPE) {
                case 14:
                case 15:
                    IgnoreWlCfEnd(frame);
                    break;
                }
            }
            break;
        }
    } while (0);

    FreeWlMessage(&RX_BUFFERS.queues[WL_RX_MANAGEMENT], message);
    if (RX_BUFFERS.queues[WL_RX_MANAGEMENT].count)
        ScheduleWlTask(1, 7);
}
#undef RX_BUFFERS
#undef RX_MODE
#undef FRAME_TYPE
#undef FRAME_SUBTYPE
