#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    #define RemoveWlMessage RemoveWlMessageVeneer
#endif

#include "wl_service_calls.h"
#include "wl_device.h"

void FlushWlReplies(void)
{
    struct DriverMessage *message = WL_DEVICE->buffers.replies.first;

    while (message != NO_MESSAGE) {
        if (!RadioSendMessage(WL_DEVICE->replyQueue, message, 0))
            break;
        RemoveWlMessage(&WL_DEVICE->buffers.replies, message);
        message = WL_DEVICE->buffers.replies.first;
    }
}

void ResetWlPending(void)
{
    WL_DEVICE->command.pending = 0;
}
