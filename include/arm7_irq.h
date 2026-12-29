#ifndef ARM7_IRQ_H
#define ARM7_IRQ_H

#include "arm7_thread.h"

void Arm7HaltUntilReset(void);
u32 Arm7EnableIrqMask(u32 mask);
u32 Arm7DisableIrqMask(u32 mask);
void Arm7SetIrqHandlers(u32 mask, void (*handler)(void));
void Arm7SetTimerCallback(int timer, void (*handler)(void *), void *arg);

#endif
