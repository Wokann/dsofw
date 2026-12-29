#include "wl_driver_calls.h"
#include "wl_device.h"

static inline void IncrementWlQueueCount(struct WlQueue *queue)
{
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    queue->count++;
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    queue->count = queue->count + 1;
#endif
}

static inline void LinkWlTail(struct WlQueue *queue, struct DriverMessage *message)
{
    if (!queue->count) {
        message->header.link.prev = NO_MESSAGE;
        queue->first = message;
    } else {
        struct DriverMessage *last = queue->last;
        message->header.link.prev = last;
        last->header.link.next = message;
    }
    message->header.link.next = NO_MESSAGE;
    message->header.link.queue = queue->id;
}

int AppendWlMessage(struct WlQueue *queue, struct DriverMessage *message)
{
    u32 mask;

    if (message->header.link.tag != WL_MESSAGE_TAG)
        return 1;
    if (message->header.link.queue)
        return 2;
    mask = DisableWlIrqs(WL_QUEUE_IRQ);
    LinkWlTail(queue, message);
    queue->last = message;
    IncrementWlQueueCount(queue);
    EnableWlIrqs(mask);
    return 0;
}
