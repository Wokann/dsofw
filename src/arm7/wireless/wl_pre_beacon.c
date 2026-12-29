#include "wl_irq.h"

void OnWlPreBeacon(void)
{
    struct WlLink *link = &WL_DEVICE->link;
    WL_IF = 0x8000;
    if (link->state == WL_ACTIVE && link->beaconLossLimit &&
        link->listenIntervalCopy == link->listenInterval) {
    #if FW_REGION == INTL && FW_INTL_VERSION < 3
        link->missedBeacons++;
    #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
        link->missedBeacons = link->missedBeacons + 1;
    #endif
        if (link->missedBeacons > link->beaconLossLimit) {
            link->missedBeacons = 0;
            ScheduleWlTask(1, 13);
        }
    }
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    WL_DEVICE->link.powerStateBit1 = 1;
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    link->powerStateBit1 = 1;
#endif
}
