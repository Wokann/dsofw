#include "wl_service_calls.h"
#include "wl_task_call.h"
#include "wl_device.h"

void FlagWlError(u16 flags)
{
    u32 mask = DisableWlIrqs(WL_QUEUE_IRQ);

    WL_DEVICE->link.errorFlags |= flags;
    EnableWlIrqs(mask);
    ScheduleWlTask(2, 21);
}
