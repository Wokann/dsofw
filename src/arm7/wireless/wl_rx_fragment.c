#include "wl_service_calls.h"
#include "wl_task_call.h"
#include "wl_fragment.h"

void CopyWlAddress(u16 *dst, const u16 *src);

void ReceiveWlFragment(void)
{
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    #define RX_BUFFERS (WL_DEVICE->buffers)
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    struct WlBuffers *buffers = &WL_DEVICE->buffers;
#define RX_BUFFERS (*buffers)
#endif
    struct DriverMessage *message = RX_BUFFERS.queues[WL_RX_FRAGMENTS].first;
    struct WlRxFrame *frame;
    struct WlFragmentKey key;

    if (message == NO_MESSAGE)
        return;
    frame = (struct WlRxFrame *)message->data;
    do {
        if (WL_DEVICE->link.state != WL_ACTIVE || frame->rx.length > WL_MAX_FRAGMENT_BODY + WL_MAC_HEADER)
            break;
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    #define RX_TO_DS frame->rx.mac.control.bits.toDs
    #define RX_FROM_DS frame->rx.mac.control.bits.fromDs
    #define RX_MORE_FRAGMENTS (frame->rx.mac.control.bits.more == 1)
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
        unsigned control = frame->rx.mac.control.value;
#define RX_TO_DS (control & 0x100)
#define RX_FROM_DS (control & 0x200)
#define RX_MORE_FRAGMENTS (control & 0x400)
#endif
        if (RX_TO_DS) {
            CopyWlAddress(key.destination, frame->rx.mac.addr3);
            if (RX_FROM_DS)
                break;
            CopyWlAddress(key.source, frame->rx.mac.addr2);
        } else {
            CopyWlAddress(key.destination, frame->rx.mac.addr1);
            if (RX_FROM_DS)
                CopyWlAddress(key.source, frame->rx.mac.addr3);
            else
                CopyWlAddress(key.source, frame->rx.mac.addr2);
        }
        key.control.value = frame->rx.mac.sequence.value;
        if (RX_MORE_FRAGMENTS && !frame->rx.mac.sequence.bits.fragment)
            BeginWlReassembly(&frame->rx, &key);
        else
            AppendWlFragment(&frame->rx, &key);
    } while (0);

    FreeWlMessage(&RX_BUFFERS.queues[WL_RX_FRAGMENTS], message);
    if (RX_BUFFERS.queues[WL_RX_FRAGMENTS].count)
        ScheduleWlTask(2, 9);
}
#undef RX_BUFFERS
#undef RX_TO_DS
#undef RX_FROM_DS
#undef RX_MORE_FRAGMENTS
