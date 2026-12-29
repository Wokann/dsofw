#include "wl_device.h"

u8 ReadWlByte(const u8 *address);
void WriteWlByte(u8 *address, u8 value);

void CopyWlConfig(unsigned offset, unsigned size, u8 *dst)
{
    const u8 *src = (const u8 *)WL_DEVICE->config;

    if (!src)
        return;
    src = (const u8 *)((u32)src + offset - WL_CONFIG_OFFSET);
    while (size) {
        WriteWlByte(dst, ReadWlByte(src++));
        dst++;
        size--;
    }
}
