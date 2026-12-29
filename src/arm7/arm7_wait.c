#include "hardware/interrupt.h"
#include "arm7_irq.h"

#define BIOS_IRQ_FLAGS (*(volatile u32 *)0x0380fff8)

u32 EnableBootIrq(void);
void Arm7SwiHalt(void);
void Arm7SwiWaitByLoop(u32 count);

void Arm7HaltUntilReset(void)
{
    for (;;) {
        Arm7DisableIrq();
        Arm7SwiHalt();
    }
}

void Arm7WaitCycles(unsigned cycles)
{
    Arm7SwiWaitByLoop(cycles / 4);
}

void Arm7WaitForIrq(int clear, u32 bits)
{
    u32 mask = Arm7DisableIrq();
    u16 saved = REG_IME;

    REG_IME = 1;
    if (clear)
        BIOS_IRQ_FLAGS &= ~bits;
    /* A different IRQ can also wake the CPU. Check the requested bits again.
     * 其他中断也能唤醒 CPU，醒来后还要检查目标标志位。 */
    while (!(bits & BIOS_IRQ_FLAGS)) {
        Arm7SwiHalt();
        EnableBootIrq();
        Arm7DisableIrq();
    }
    BIOS_IRQ_FLAGS &= ~bits;
    (void)REG_IME;
    REG_IME = saved;
    Arm7RestoreIrq(mask);
}
