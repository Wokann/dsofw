#include "timer.h"

u16 ReservedTimers;
u16 TickInitialized __attribute__((aligned(4)));
int ResetCounter;
volatile u64 TickOverflows;

void HandleTickOverflow(void);

void InitTick(void)
{
    if (TickInitialized)
        return;
    TickInitialized = 1;
    ReserveTimer(0);
    TickOverflows = 0;
    TIMER0_CONTROL = 0;
    TIMER0_DATA = 0;
    TIMER0_CONTROL = TIMER_IRQ_DIV64;
    Arm9SetIrqHandlers(IRQ_TIMER0, HandleTickOverflow);
    Arm9EnableIrqs(IRQ_TIMER0);
    ResetCounter = 0;
}

void HandleTickOverflow(void)
{
    TickOverflows++;
    if (ResetCounter) {
        TIMER0_CONTROL = 0;
        TIMER0_DATA = 0;
        TIMER0_CONTROL = TIMER_IRQ_DIV64;
        ResetCounter = 0;
    }
    SetTimerCallback(0, (void (*)(void *))HandleTickOverflow, 0);
}

u64 GetTick(void)
{
    u32 mask = Arm9DisableIrqReturnPriorMask();
    volatile u16 low = TIMER0_DATA;
    volatile u64 high = TickOverflows & 0xffffffffffffULL;

    /* Account for a wrap before the pending IRQ updates the counter.
     * 溢出中断尚未处理时，补上刚回绕的一轮计数。 */
    if ((REG_IF & IRQ_TIMER0) && !(low & 0x8000))
        high++;
    Arm9RestoreIrqMask(mask);
    return (high << 16) | low;
}

void ReserveTimer(unsigned timer)
{
    ReservedTimers |= 1 << timer;
}
