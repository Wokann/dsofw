#include "arm7_thread.h"

SwitchCallback Arm7SystemSwitchCallback;

u32 Arm7GetProcessorMode(void);
int SaveThreadContext(struct ThreadContext *ctx);
void LoadThreadContext(struct ThreadContext *ctx);

void Arm7Reschedule(void)
{
    struct Scheduler *info = &Arm7Scheduler;
    struct Thread *current, *next;

    /* Defer a switch until IRQ return. / 中断中只标记请求，返回时再切换。 */
    if (info->disabled || Arm7GetProcessorMode() == 0x12) {
        info->pending = 1;
        return;
    }
    current = *Arm7CurrentThread;
    next = Arm7FindReadyThread();
    if (current != next && next) {
        if (SaveThreadContext(&current->context))
            return;
        if (Arm7SystemSwitchCallback)
            Arm7SystemSwitchCallback(current, next);
        if (info->onSwitch)
            info->onSwitch(current, next);
        Arm7Scheduler.current = next;
        LoadThreadContext(&next->context);
    }
}

SwitchCallback Arm7SetThreadSwitchCallback(SwitchCallback callback)
{
    u32 mask = Arm7DisableIrq();
    SwitchCallback previous = Arm7Scheduler.onSwitch;

    Arm7Scheduler.onSwitch = callback;
    Arm7RestoreIrq(mask);
    return previous;
}
