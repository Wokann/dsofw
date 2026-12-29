#include "wl_device.h"

void ClearWlManagement(u16 value, void *dst, unsigned size);

void InitWlManagement(void)
{
    volatile u16 zero = 0;
    ClearWlManagement(zero, &WL_DEVICE->management, sizeof(WL_DEVICE->management));
}
