#include "wl_device.h"

extern const u16 WlCrcTable[16];

void SetWlRandomParams(u32 multiplier, u32 increment)
{
    WL_DEVICE->random.multiplier = (multiplier & 0xfff8) + 5;
    WL_DEVICE->random.increment = increment | 1;
}

void SeedWlRandom(u16 seed)
{
    WL_DEVICE->random.seed = seed;
}

u16 NextWlRandom(void)
{
    WL_DEVICE->random.seed = WL_DEVICE->random.increment + WL_DEVICE->random.seed * (u32)WL_DEVICE->random.multiplier;
    return WL_DEVICE->random.seed;
}

u16 UpdateWlCrc(u8 value, u16 crc)
{
    return UpdateConfigCrc(value, crc, WlCrcTable);
}
