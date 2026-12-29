#include "radio_boot.h"

void Arm7WaitCycles(u32 count);

void PowerUpRadio(void)
{
    WIFI_POWER_US = 0;
    Arm7WaitCycles(0x51d23);
    BB_POWER = 0;
}

void PowerDownRadio(u16 type)
{
    u32 value;

    switch (type) {
    case 2:
        WriteBootRf(0xc008);
        break;
    case 3:
        break;
    }
    value = ReadBootBaseband(0x1e);
    value |= 0x3f;
    WriteBootBaseband(0x1e, value);
    BB_POWER = 0x800d;
    WIFI_POWER_US = 1;
}
