#ifndef ARM7_KEYS_H
#define ARM7_KEYS_H

#include "timer.h"

#define KEY_XY (*(volatile u16 *)0x04000136)
enum { RCNT_GPIO = 0x8000 };

void Arm7UpdateRcnt(u16 mask, u16 value);
void Arm7SetRcntMode(u32 mode);

#endif
