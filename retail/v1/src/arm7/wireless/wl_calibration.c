#include "wl_device.h"
#include "wl_registers.h"

void CopyWlConfig(unsigned offset, unsigned size, u8 *dst);
void FillWlRadioParams(u16 value, void *dst, u32 size);

void LoadWlRadioParams(void)
{
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    #define radioPtr (&WL_DEVICE->radio)
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    struct WlRadio *radioPtr = &WL_DEVICE->radio;
#endif
    volatile u16 zero = 0;

    FillWlRadioParams(zero, radioPtr, sizeof(*radioPtr));
    CopyWlConfig(RF_PARAMS_OFFSET, 1, (u8 *)&radioPtr->params.type);
    CopyWlConfig(RF_PARAMS_OFFSET + 1, 1, (u8 *)&radioPtr->params.width);
    CopyWlConfig(RF_PARAMS_OFFSET + 2, 1, (u8 *)&radioPtr->params.count);
    CopyWlConfig(RF_PARAMS_OFFSET + 3, 1, (u8 *)&radioPtr->params.rfChannelRows);
#undef radioPtr
}

void InitWlRegisters(void)
{
    u32 i;

    for (i = 0; i < WL_INIT_REGISTER_COUNT; i++)
        WL_REGISTER(WlInitRegisters[i].offset) = WlInitRegisters[i].value;
}

void InitWlBaseband(void)
{
    u32 i, offset, value;

    BB_MODE = 0x100;
    offset = BASEBAND_OFFSET;
    value = 0;
    for (i = 0; i < BASEBAND_COUNT; i++) {
        CopyWlConfig(offset, 1, (u8 *)&value);
        WriteWlBaseband(i, value);
        offset++;
    }
}
