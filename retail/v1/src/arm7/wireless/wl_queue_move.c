#include "wl_driver_calls.h"
#include "wl_device.h"

int MoveWlMessage(struct WlQueue *src, struct WlQueue *dst, struct DriverMessage *message)
{
    u32 mask;
    int result;

    if (message->header.link.tag != WL_MESSAGE_TAG)
        return 1;
    mask = DisableWlIrqs(WL_QUEUE_IRQ);
    result = RemoveWlMessage(src, message);
    if (!result)
        result = AppendWlMessage(dst, message);
    EnableWlIrqs(mask);
    return result;
}

int AppendWlMessage(struct WlQueue *queue, struct DriverMessage *message);

int RemoveWlMessage(struct WlQueue *queue, struct DriverMessage *message);
