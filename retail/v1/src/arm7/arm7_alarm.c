#include "types.h"
#include "arm7_alarm.h"
#include "arm7_irq.h"

#define ARM7_IRQ_FLAGS (*(volatile u32 *)0x0380fff8)

static void InsertAlarm(struct TimerAlarm *alarm, u64 fire)
{
    struct TimerAlarm *p;

    /* Skip missed periods without shifting the phase. / 跳过错过的周期，保持原定相位。 */
    if (alarm->period) {
        u64 now = Arm7GetTick();
        fire = alarm->start;
        if (fire < now) {
            u64 period = alarm->period;
            fire += period * ((now - fire) / period + 1);
        }
    }
    alarm->fire = fire;
    for (p = Arm7AlarmQueue.head; p; p = p->next) {
        if ((s64)(fire - p->fire) < 0) {
            alarm->prev = p->prev;
            p->prev = alarm;
            alarm->next = p;
            if (alarm->prev) {
                alarm->prev->next = alarm;
            } else {
                Arm7AlarmQueue.head = alarm;
                Arm7ProgramAlarmTimer(alarm);
            }
            return;
        }
    }
    alarm->next = 0;
    p = Arm7AlarmQueue.tail;
    Arm7AlarmQueue.tail = alarm;
    alarm->prev = p;
    if (p) {
        p->next = alarm;
    } else {
        Arm7AlarmQueue.head = Arm7AlarmQueue.tail = alarm;
        Arm7ProgramAlarmTimer(alarm);
    }
}

void Arm7SetAlarm(struct TimerAlarm *alarm, u64 delay, AlarmHandler handler, void *arg)
{
    u32 mask;

    if (!alarm || alarm->handler)
        Arm7HaltUntilReset();
    mask = Arm7DisableIrq();
    alarm->period = 0;
    alarm->handler = handler;
    alarm->arg = arg;
    InsertAlarm(alarm, delay + Arm7GetTick());
    Arm7RestoreIrq(mask);
}

void Arm7SetPeriodicAlarm(struct TimerAlarm *alarm, u64 start, u64 period,
                          AlarmHandler handler, void *arg)
{
    u32 mask;

    if (!alarm || alarm->handler)
        Arm7HaltUntilReset();
    mask = Arm7DisableIrq();
    alarm->period = period;
    alarm->start = start;
    alarm->handler = handler;
    alarm->arg = arg;
    InsertAlarm(alarm, 0);
    Arm7RestoreIrq(mask);
}

void Arm7CancelAlarm(struct TimerAlarm *alarm)
{
    u32 mask = Arm7DisableIrq();
    struct TimerAlarm *next;

    if (!alarm->handler) {
        Arm7RestoreIrq(mask);
        return;
    }
    next = alarm->next;
    if (!next)
        Arm7AlarmQueue.tail = alarm->prev;
    else
        next->prev = alarm->prev;
    if (alarm->prev)
        alarm->prev->next = next;
    else {
        Arm7AlarmQueue.head = next;
        if (next)
            Arm7ProgramAlarmTimer(next);
    }
    alarm->handler = 0;
    alarm->period = 0;
    Arm7RestoreIrq(mask);
}

void Arm7DispatchAlarm(void)
{
    u64 now;
    struct TimerAlarm *alarm;
    AlarmHandler handler;

    TIMER1_CONTROL = 0;
    Arm7DisableIrqMask(IRQ_TIMER1);
    ARM7_IRQ_FLAGS |= IRQ_TIMER1;
    now = Arm7GetTick();
    alarm = Arm7AlarmQueue.head;
    if (!alarm)
        return;
    if (now < alarm->fire) {
        Arm7ProgramAlarmTimer(alarm);
        return;
    }

    Arm7AlarmQueue.head = alarm->next;
    if (!Arm7AlarmQueue.head)
        Arm7AlarmQueue.tail = 0;
    else
        Arm7AlarmQueue.head->prev = 0;
    handler = alarm->handler;
    if (!alarm->period)
        alarm->handler = 0;
    if (handler)
        handler(alarm->arg);
    if (alarm->period) {
        alarm->handler = handler;
        InsertAlarm(alarm, 0);
    }
    if (Arm7AlarmQueue.head)
        Arm7ProgramAlarmTimer(Arm7AlarmQueue.head);
}
