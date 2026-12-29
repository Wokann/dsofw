#include "wl_device.h"

void WriteWlByte(u8 *address, u8 value)
{
    if ((u32)address & 1) {
        volatile u16 *p = (volatile u16 *)(address - 1);
        *p = (*p & 0xff) | (value << 8);
    } else {
        volatile u16 *p = (volatile u16 *)address;
        *p = (*p & 0xff00) | (value & 0xff);
    }
}

u8 ReadWlByte(const u8 *address)
{
    u8 value;

    if ((u32)address & 1)
        value = (u8)(*(const volatile u16 *)(address - 1) >> 8);
    else
        value = (u8)*(const volatile u16 *)address;
    return value & 0xff;
}
