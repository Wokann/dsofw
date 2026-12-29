#include "wl_driver_calls.h"
#include "wl_device.h"

void ReceiveWlRequest(void)
{
    struct DriverMessage *message;

    RadioReceiveMessage(WL_DEVICE->requestQueue, (void **)&message, 1);
    QueueWlRequest(&message);
    ScheduleWlTask(3, WL_RECEIVE);
}
