#include "wl_irq.h"

void OnWlPreBeacon(void)
{
    struct WlLink *link = &WL_DEVICE->link;
    WL_IF = 0x8000;
    if (link->state == WL_ACTIVE && link->beaconLossLimit &&
        link->listenIntervalCopy == link->listenInterval) {
        link->missedBeacons++;
        if (link->missedBeacons > link->beaconLossLimit) {
            link->missedBeacons = 0;
            ScheduleWlTask(1, 13);
        }
    }
    WL_DEVICE->link.powerStateBit1 = 1;
}
