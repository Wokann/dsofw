#ifndef HARDWARE_INTERRUPT_H
#define HARDWARE_INTERRUPT_H

#include "types.h"

#define REG_IME             (*(vu16 *)0x04000208)
#define REG_IE              (*(vu32 *)0x04000210)
#define REG_IF              (*(vu32 *)0x04000214)

#endif
