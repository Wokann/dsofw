#include "wl_service_calls.h"
#include "wl_task_call.h"
#include "wl_device.h"

void FlagWlError(u16 flags)
{
    u32 mask = DisableWlIrqs(WL_QUEUE_IRQ);

#if FW_REGION == INTL && FW_INTL_VERSION < 3
    WL_DEVICE->link.errorFlags |= flags;
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    WL_DEVICE->link.errorFlags = WL_DEVICE->link.errorFlags | flags;
#endif
    EnableWlIrqs(mask);
    ScheduleWlTask(2, 21);
}
