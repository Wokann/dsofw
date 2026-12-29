#include "wl_service_calls.h"
#include "wl_device.h"

void ChangeWlState(u16 state);
void StopWlActivity(void);
void ResetWlDevice(void);
void ClearWlCounters(void);

int WlPowerOff(struct DriverMessage *request, struct DriverReply *reply)
{
    reply->words = 1;
    if (WL_DEVICE->link.state == WL_OFF || WL_DEVICE->link.state == WL_IDLE) {
        ChangeWlState(WL_OFF);
        return 0;
    }
    return 1;
}

int WlEnterIdle(struct DriverMessage *request, struct DriverReply *reply)
{
    int result = 1;

    reply->words = 1;
    if ((u32)WL_DEVICE->link.state <= WL_READY && !WL_DEVICE->link.busy) {
        if (CheckWlConfig(0))
            result = 14;
        else {
            ChangeWlState(WL_IDLE);
            result = 0;
        }
    }
    return result;
}

int WlEnterReady(struct DriverMessage *request, struct DriverReply *reply)
{
    reply->words = 1;
    if (WL_DEVICE->link.state == WL_IDLE || (WL_DEVICE->link.state == WL_READY && !WL_DEVICE->link.busy)) {
        ChangeWlState(WL_READY);
        return 0;
    }
    return 1;
}

int WlReset(struct DriverMessage *request, struct DriverReply *reply)
{
    reply->words = 1;
    if ((u32)WL_DEVICE->link.state >= WL_READY)
        StopWlActivity();
    ResetWlDevice();
    return 0;
}

int WlClearCounters(struct DriverMessage *request, struct DriverReply *reply)
{
    if (WL_DEVICE->link.state == WL_OFF)
        return 1;
    reply->words = 1;
    ClearWlCounters();
    return 0;
}
