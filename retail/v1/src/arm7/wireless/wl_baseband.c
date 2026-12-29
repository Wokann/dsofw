#include "wl_device.h"
#include "wl_registers.h"

void CopyWlConfig(unsigned offset, unsigned size, u8 *dst);
u16 UpdateWlCrc(u8 value, u16 crc);

u32 ReadWlBaseband(u32 index)
{
    while (BB_BUSY & 1) {}
    BB_CONTROL = 0x6000 | index;
    while (BB_BUSY & 1) {}

    return BB_READ;
}

int WriteWlBaseband(u32 index, u32 value)
{
    u32 i = 0;
    while (BB_BUSY & 1) {
        if (i++ > 10000)
            return -1;
    }
    BB_WRITE = value;
    BB_CONTROL = 0x5000 | index;
    i = 0;
    while (BB_BUSY & 1) {
        if (i++ > 10000)
            return -1;
    }
    return 0;
}

void WriteWlRf(u32 value)
{
    while (RF_BUSY & 1) {}
    RF_LOW = value;
    RF_HIGH = value >> 16;
    while (RF_BUSY & 1) {}
}

u16 CalculateWlConfigCrc(void)
{
    u32 offset = BASEBAND_OFFSET, i;
    u16 crc = 0;
    u32 value = 0;

    for (i = 0; i < BASEBAND_COUNT; i++) {
        CopyWlConfig(offset, 1, (u8 *)&value);
        /* Only bit 7 of BB[1] contributes. / 基带寄存器 1 只取位 7。 */
        if (i == 1)
            value &= 0x80;
        crc = UpdateWlCrc((u8)value, crc);
        offset++;
    }
    return crc;
}
