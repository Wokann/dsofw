#include "wl_service_calls.h"
#include "wl_task_call.h"
#include "wl_fragment.h"

void CopyWlAddress(u16 *dst, const u16 *src);

void ReceiveWlFragment(void)
{
    #define RX_BUFFERS (WL_DEVICE->buffers)
    struct DriverMessage *message = RX_BUFFERS.queues[WL_RX_FRAGMENTS].first;
    struct WlRxFrame *frame;
    struct WlFragmentKey key;

    if (message == NO_MESSAGE)
        return;
    frame = (struct WlRxFrame *)message->data;
    do {
        if (WL_DEVICE->link.state != WL_ACTIVE || frame->rx.length > WL_MAX_FRAGMENT_BODY + WL_MAC_HEADER)
            break;
    #define RX_TO_DS frame->rx.mac.control.bits.toDs
    #define RX_FROM_DS frame->rx.mac.control.bits.fromDs
    #define RX_MORE_FRAGMENTS (frame->rx.mac.control.bits.more == 1)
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
