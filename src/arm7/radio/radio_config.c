#include "radio_boot.h"

static const u16 RadioCrcTable[16] = WL_CRC_TABLE;

static u16 UpdateRadioCrc(u8 value, u16 crc);

int CheckRadioConfig(void)
{
    u16 stored, length;
    u8 value;
    u32 offset = WL_CONFIG_OFFSET;
    u32 i;
    u16 crc;

    ReadRadioFlash(offset, 2, &stored);
    offset += 2;
    ReadRadioFlash(offset, 2, &length);
    /* The boot check includes the length bytes and uses a strict upper bound.
     * 启动校验包含长度字段，且长度必须小于上限。 */
    if (length < WL_CONFIG_MAX) {
        crc = 0;
        for (i = 0; i < length; i++) {
            ReadRadioFlash(offset, 1, &value);
            offset++;
            crc = UpdateRadioCrc(value, crc);
        }
        if (crc == stored)
            return 1;
        return 0;
    }
    return 0;
}


static u16 UpdateRadioCrc(u8 value, u16 crc)
{
    return UpdateConfigCrc(value, crc, RadioCrcTable);
}
