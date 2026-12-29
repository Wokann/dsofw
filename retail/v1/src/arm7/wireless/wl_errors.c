#include "wl_service_calls.h"
#include "wl_device.h"

void FlagWlError(u16 flags);

void ReportWlErrors(void)
{
    struct DriverMessage *message;
    u32 mask;

    if (!WL_DEVICE->link.errorFlags)
        return;
    message = AllocWlMessage(&WL_DEVICE->buffers.events, 18);
    if (!message) {
        /* Reschedule only on the original driver. / 仅旧版驱动在分配失败后重新调度。 */
        FlagWlError(1);
        return;
    }
    message->operation = 0x186;
    message->words = 1;
    mask = DisableWlIrqs(WL_QUEUE_IRQ);

    message->data[0] = WL_DEVICE->link.errorFlags;
    WL_DEVICE->link.errorFlags = 0;

    EnableWlIrqs(mask);
    SendWlReply(&WL_DEVICE->buffers.events, message);
}
