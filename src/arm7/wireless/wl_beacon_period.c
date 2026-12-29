#include "wl_device.h"

#define WL_BEACON_INTERVAL (*(volatile u16 *)0x0480808c)
#define WL_LISTEN_COUNT (*(volatile u16 *)0x04808088)
#define WL_LISTEN_INTERVAL (*(volatile u16 *)0x0480808e)

int SetWlLifetime(u16 value);

int SetWlBeaconInterval(u16 interval)
{
    if (interval < 10 || interval > 1000)
        return 5;
    WL_DEVICE->link.beaconInterval = interval;
    WL_BEACON_INTERVAL = interval;
    SetWlLifetime(WL_DEVICE->settings.lifetimeFactor);
    return 0;
}

int SetWlDtimPeriod(u16 period)
{
    if (period < 1 || period > 255)
        return 5;
    WL_DEVICE->link.dtimPeriod = period;
    WL_LISTEN_INTERVAL = period;
#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    WL_LISTEN_COUNT = 0;
#endif
    return 0;
}
