#include "wl_device.h"

extern const u16 WlCrcTable[16];

void SetWlRandomParams(u32 multiplier, u32 increment)
{
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    WL_DEVICE->random.multiplier = (multiplier & 0xfff8) + 5;
    WL_DEVICE->random.increment = increment | 1;
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    struct WlRandomState *state = &WL_DEVICE->random;

    state->multiplier = (multiplier & 0xfff8) + 5;
    state->increment = increment | 1;
#endif
}

void SeedWlRandom(u16 seed)
{
    WL_DEVICE->random.seed = seed;
}

u16 NextWlRandom(void)
{
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    WL_DEVICE->random.seed = WL_DEVICE->random.increment + WL_DEVICE->random.seed * (u32)WL_DEVICE->random.multiplier;
    return WL_DEVICE->random.seed;
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    struct WlRandomState *state = &WL_DEVICE->random;

    state->seed = state->increment + state->seed * (u32)state->multiplier;
    return state->seed;
#endif
}

u16 UpdateWlCrc(u8 value, u16 crc)
{
    return UpdateConfigCrc(value, crc, WlCrcTable);
}
