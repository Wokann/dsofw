#include "wl_driver_calls.h"
#include "wl_device.h"

int RemoveWlMessage(struct WlQueue *queue, struct DriverMessage *message)
{
    u32 mask;

    if (message->header.link.tag != WL_MESSAGE_TAG)
        return 1;
    if (message->header.link.queue != queue->id)
        return 2;
    mask = DisableWlIrqs(WL_QUEUE_IRQ);
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    queue->count--;
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    queue->count = queue->count - 1;
#endif
    if (!queue->count) {
        queue->first = NO_MESSAGE;
        queue->last = NO_MESSAGE;
    } else if (message == queue->first) {
        queue->first = message->header.link.next;
        queue->first->header.link.prev = NO_MESSAGE;
    } else if (message == queue->last) {
        queue->last = message->header.link.prev;
        queue->last->header.link.next = NO_MESSAGE;
    } else {
        message->header.link.next->header.link.prev = message->header.link.prev;
        message->header.link.prev->header.link.next = message->header.link.next;
    }
    message->header.link.queue = 0;
    EnableWlIrqs(mask);
    return 0;
}
