#include "wl_device.h"

void AccumulateWlCounters(void);
void CopyWlCounters(const void *src, void *dst, u32 size);

int WlReadCounters(struct DriverMessage *request, struct DriverReply *reply)
{
    if (WL_DEVICE->link.state == WL_OFF)
        return 1;
    reply->words = 92;
    AccumulateWlCounters();
    CopyWlCounters(WL_DEVICE->counters, &reply->data[1], sizeof(WL_DEVICE->counters));
    return 0;
}

int WlReadState(struct DriverMessage *request, struct DriverReply *reply)
{
    reply->words = 2;
    reply->data[0] = WL_DEVICE->link.state;
    return 0;
}
