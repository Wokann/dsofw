#include "arm7_alarm.h"
#include "arm7_irq.h"

volatile u64 Arm7TickOverflows;
int Arm7ResetCounter;
u16 Arm7TickInitialized __attribute__((aligned(4)));
u16 Arm7ReservedTimers __attribute__((aligned(4)));

void Arm7HandleTickOverflow(void);

void Arm7InitTick(void)
{
    if (Arm7TickInitialized)
        return;
    Arm7TickInitialized = 1;
    Arm7ReserveTimer(0);
    Arm7TickOverflows = 0;
    TIMER0_CONTROL = 0;
    TIMER0_DATA = 0;
    TIMER0_CONTROL = TIMER_IRQ_DIV64;
    Arm7SetIrqHandlers(IRQ_TIMER0, Arm7HandleTickOverflow);
    Arm7EnableIrqMask(IRQ_TIMER0);
    Arm7ResetCounter = 0;
}

int Arm7TickReady(void)
{
    return Arm7TickInitialized;
}

void Arm7HandleTickOverflow(void)
{
    Arm7TickOverflows++;
    if (Arm7ResetCounter) {
        TIMER0_CONTROL = 0;
        TIMER0_DATA = 0;
        TIMER0_CONTROL = TIMER_IRQ_DIV64;
        Arm7ResetCounter = 0;
    }
    Arm7SetTimerCallback(0, (void (*)(void *))Arm7HandleTickOverflow, 0);
}

u64 Arm7GetTick(void)
{
    u32 mask = Arm7DisableIrq();
    volatile u16 low = TIMER0_DATA;
    volatile u64 high = Arm7TickOverflows & 0xffffffffffffULL;

    /* Account for a wrap before the pending IRQ updates the counter.
     * 溢出中断尚未处理时，补上刚回绕的一轮计数。 */
    if ((REG_IF & IRQ_TIMER0) && !(low & 0x8000))
        high++;
    Arm7RestoreIrq(mask);
    return (high << 16) | low;
}

void Arm7ReserveTimer(unsigned timer)
{
    Arm7ReservedTimers |= 1 << timer;
}
