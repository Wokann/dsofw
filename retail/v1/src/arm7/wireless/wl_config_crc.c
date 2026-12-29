#include "wl_device.h"

u8 ReadWlByte(const u8 *address);
u16 UpdateWlCrc(u8 value, u16 crc);

int CheckWlConfig(u32 *report)
{
    unsigned crc, stored;
    unsigned length = WL_DEVICE->config->length;
    const u8 *src;

    if (length < WL_CONFIG_MIN || length > WL_CONFIG_MAX)
        return 2;
    src = (const u8 *)&WL_DEVICE->config->length;
    crc = 0;
    while (length) {
        crc = UpdateWlCrc((u8)(int)ReadWlByte(src++), (u16)crc);
        length--;
    }
    stored = WL_DEVICE->config->crc;
    if (report)
        *report = (crc << 16) | stored;
    if (crc != stored)
        return 1;
    return 0;
}
