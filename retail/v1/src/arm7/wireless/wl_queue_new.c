#include "wl_driver_calls.h"
#include "wl_device.h"

static inline void IncrementWlQueueCount(struct WlQueue *queue)
{
    queue->count++;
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

int QueueNewWlMessage(struct WlQueue *queue, struct DriverMessage *message)
{
    u32 mask = DisableWlIrqs(WL_QUEUE_IRQ);

    LinkWlTail(queue, message);
    message->header.link.tag = WL_MESSAGE_TAG;
    queue->last = message;
    IncrementWlQueueCount(queue);
    EnableWlIrqs(mask);
    return 0;
}
