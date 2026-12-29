#ifndef WL_FLASH_H
#define WL_FLASH_H

#include "types.h"

enum {
    WL_CONFIG_OFFSET = 0x2a,
    WL_CONFIG_MIN = 0xa4,
    WL_CONFIG_MAX = 0x1d6,
    RF_PARAMS_OFFSET = 0x40,
    BASEBAND_OFFSET = 0x64,
    BASEBAND_COUNT = 0x69,
    RF_DATA_OFFSET = 0xce
};

/* Each byte read from flash is expanded into a halfword.
 * 闪存中的四个字节读入后分别占用一个半字。 */
struct RadioParams {
    u16 type, width, count, rfChannelRows;
};

/* The boot code and the wireless driver use separate copies.
 * 启动代码与无线驱动各自保留一份查表数据。 */
#define WL_CRC_TABLE { \
    0x0000, 0xcc01, 0xd801, 0x1400, 0xf001, 0x3c00, 0x2800, 0xe401, \
    0xa001, 0x6c00, 0x7800, 0xb401, 0x5000, 0x9c01, 0x8801, 0x4400 \
}

static inline u16 UpdateConfigCrc(u8 value, u16 crc, const u16 *table)
{
    u16 n = table[crc & 15];
    crc = (u16)((crc >> 4) & 0xfff);
    crc = crc ^ n ^ table[value & 15];
    n = table[crc & 15];
    crc = (u16)((crc >> 4) & 0xfff);
    crc = crc ^ n ^ table[(value >> 4) & 15];
    return crc;
}

static inline void WaitFlashWriteDisable(void (*readStatus)(u8 *))
{
    u32 status = 2;

    while (status & 2)
        readStatus((u8 *)&status);
}

#endif
