#include "arm7_keys.h"

#define RCNT (*(volatile u16 *)0x04000134)

void Arm7UpdateRcnt(u16 mask, u16 value)
{
    RCNT = (~mask & RCNT) | value;
}

void Arm7SetRcntMode(u32 mode)
{
    Arm7UpdateRcnt(0xc000, (u16)mode);
}
