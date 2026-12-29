#include "wl_device.h"

void FillWlBeaconTable(u16 value, void *dst, unsigned size);

void ClearWlBeacons(void)
{
    volatile u16 zero = 0;
    FillWlBeaconTable(zero, WL_DEVICE->beacons, sizeof(WL_DEVICE->beacons));
}

void AgeWlBeacons(void)
{
    struct WlBeaconEntry *entry = WL_DEVICE->beacons;
    unsigned i;

    /* V1 processes the first slot four times without advancing the pointer.
     * V1 未递增指针，四次循环都处理首项。 */
    for (i = 0; i < 4; i++) {
        if (entry->lifetime && !--entry->lifetime)
            entry->signal = 0;
    }
}
