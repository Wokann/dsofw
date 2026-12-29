#include "wl_service_calls.h"
#include "wl_device.h"

void FlagWlError(u16 flags);

void ReportWlErrors(void)
{
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    struct DriverMessage *message;
    u32 mask;

    if (!WL_DEVICE->link.errorFlags)
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    struct WlLink *link = &WL_DEVICE->link;
    struct DriverMessage *message;
    u32 mask;

    if (!link->errorFlags)
#endif
        return;
    message = AllocWlMessage(&WL_DEVICE->buffers.events, 18);
    if (!message) {
    #if FW_REGION == INTL && FW_INTL_VERSION < 3
        /* Reschedule only on the original driver. / 仅旧版驱动在分配失败后重新调度。 */
        FlagWlError(1);
    #endif
        return;
    }
    message->operation = 0x186;
    message->words = 1;
    mask = DisableWlIrqs(WL_QUEUE_IRQ);

#if FW_REGION == INTL && FW_INTL_VERSION < 3
    message->data[0] = WL_DEVICE->link.errorFlags;
    WL_DEVICE->link.errorFlags = 0;
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    message->data[0] = link->errorFlags;
    link->errorFlags = 0;
#endif

    EnableWlIrqs(mask);
    SendWlReply(&WL_DEVICE->buffers.events, message);
}
