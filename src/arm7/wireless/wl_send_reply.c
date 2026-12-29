#include "wl_driver_calls.h"
#include "wl_device.h"
#include "wl_command.h"

void SendWlReply(struct WlQueue *queue, struct DriverMessage *message)
{
    if (WL_DEVICE->buffers.replies.count) {
        MoveWlMessage(queue, &WL_DEVICE->buffers.replies, message);
        ScheduleWlTask(2, WL_FLUSH);
    } else if (RadioSendMessage(WL_DEVICE->replyQueue, message, 0)) {
        RemoveWlMessage(queue, message);
    } else {
        MoveWlMessage(queue, &WL_DEVICE->buffers.replies, message);
    }
}
