#ifndef TIMER_H
#define TIMER_H

#include "hardware/interrupt.h"
#include "types.h"

#define TIMER0_DATA (*(volatile u16 *)0x04000100)
#define TIMER0_CONTROL (*(volatile u16 *)0x04000102)
#define TIMER1_DATA (*(volatile u16 *)0x04000104)
#define TIMER1_CONTROL (*(volatile u16 *)0x04000106)

enum { TIMER_IRQ_DIV64 = 0xc1, IRQ_VCOUNT = 4, IRQ_TIMER0 = 8, IRQ_TIMER1 = 16 };

u32 Arm9DisableIrqReturnPriorMask(void);
u32 Arm9RestoreIrqMask(u32 mask);
u32 Arm9EnableIrqs(u32 bits);
u32 Arm9DisableIrqs(u32 bits);
void Arm9SetIrqHandlers(u32 bits, void (*handler)(void));
void SetTimerCallback(int timer, void (*callback)(void *), void *arg);
void ReserveTimer(unsigned timer);
void InitTick(void);
u64 GetTick(void);

#endif
