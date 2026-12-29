#include "wl_device.h"

void QueueWlRequest(struct DriverMessage **message)
{
    if (*message) {
        QueueNewWlMessage(&WL_DEVICE->buffers.requests, *message);
        ScheduleWlTask(2, WL_DISPATCH);
    }
}
