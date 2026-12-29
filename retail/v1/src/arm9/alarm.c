#include "types.h"
#include "timer_alarm.h"
#include "dtcm.h"

u16 AlarmInitialized;
struct {
    struct TimerAlarm *head, *tail;
} AlarmQueue;

void AlarmIrqEntry(void *arg);
void HaltUntilReset(void);

static void ProgramAlarmTimer(struct TimerAlarm *alarm)
{
    u64 now = GetTick();
    s64 delay;

    TIMER1_CONTROL = 0;
    delay = alarm->fire - now;
    SetTimerCallback(1, AlarmIrqEntry, 0);
    /* Retry overdue alarms promptly and recheck long delays after a full timer cycle.
     * 已到期的任务尽快触发，超出计时范围的任务等待一整轮再检查。 */
    TIMER1_DATA = delay < 0 ? 0xfffe : delay < 0x10000 ? (u16)~delay : 0;
    TIMER1_CONTROL = TIMER_IRQ_DIV64;
    Arm9EnableIrqs(IRQ_TIMER1);
}

void InitAlarms(void)
{
    if (AlarmInitialized)
        return;
    AlarmInitialized = 1;
    ReserveTimer(1);
    AlarmQueue.head = 0;
    AlarmQueue.tail = 0;
    Arm9DisableIrqs(IRQ_TIMER1);
}

void CreateAlarm(struct TimerAlarm *alarm)
{
    alarm->handler = 0;
    alarm->tag = 0;
}

static void InsertAlarm(struct TimerAlarm *alarm, u64 fire)
{
    struct TimerAlarm *p;

    /* Skip missed periods without shifting the phase. / 跳过错过的周期，保持原定相位。 */
    if (alarm->period) {
        u64 now = GetTick();
        fire = alarm->start;
        if (fire < now)
            fire += (s64)alarm->period * (s64)((now - fire) / alarm->period + 1);
    }
    alarm->fire = fire;
    for (p = AlarmQueue.head; p; p = p->next) {
        if ((s64)(fire - p->fire) < 0) {
            alarm->prev = p->prev;
            p->prev = alarm;
            alarm->next = p;
            if (alarm->prev) {
                alarm->prev->next = alarm;
            } else {
                AlarmQueue.head = alarm;
                ProgramAlarmTimer(alarm);
            }
            return;
        }
    }
    alarm->next = 0;
    p = AlarmQueue.tail;
    AlarmQueue.tail = alarm;
    alarm->prev = p;
    if (p) {
        p->next = alarm;
    } else {
        AlarmQueue.head = AlarmQueue.tail = alarm;
        ProgramAlarmTimer(alarm);
    }
}

void SetAlarm(struct TimerAlarm *alarm, u64 delay, AlarmHandler handler, void *arg)
{
    u32 mask;

    if (!alarm || alarm->handler)
        HaltUntilReset();
    mask = Arm9DisableIrqReturnPriorMask();
    alarm->period = 0;
    alarm->handler = handler;
    alarm->arg = arg;
    InsertAlarm(alarm, delay + GetTick());
    Arm9RestoreIrqMask(mask);
}

void CancelAlarm(struct TimerAlarm *alarm)
{
    u32 mask = Arm9DisableIrqReturnPriorMask();
    struct TimerAlarm *next;

    if (!alarm->handler) {
        Arm9RestoreIrqMask(mask);
        return;
    }
    next = alarm->next;
    if (!next)
        AlarmQueue.tail = alarm->prev;
    else
        next->prev = alarm->prev;
    if (alarm->prev)
        alarm->prev->next = next;
    else {
        AlarmQueue.head = next;
        if (next)
            ProgramAlarmTimer(next);
    }
    alarm->handler = 0;
    alarm->period = 0;
    Arm9RestoreIrqMask(mask);
}

void DispatchAlarm(void)
{
    u64 now;
    struct TimerAlarm *alarm;
    AlarmHandler handler;

    TIMER1_CONTROL = 0;
    Arm9DisableIrqs(IRQ_TIMER1);
    SetIrqFlags(IRQ_TIMER1);
    now = GetTick();
    alarm = AlarmQueue.head;
    if (!alarm)
        return;
    if (now < alarm->fire) {
        ProgramAlarmTimer(alarm);
        return;
    }

    AlarmQueue.head = alarm->next;
    if (!AlarmQueue.head)
        AlarmQueue.tail = 0;
    else
        AlarmQueue.head->prev = 0;
    handler = alarm->handler;
    if (!alarm->period)
        alarm->handler = 0;
    if (handler)
        handler(alarm->arg);
    if (alarm->period) {
        alarm->handler = handler;
        InsertAlarm(alarm, 0);
    }
    if (AlarmQueue.head)
        ProgramAlarmTimer(AlarmQueue.head);
}

void SetAlarmTag(struct TimerAlarm *alarm, u32 tag)
{
    alarm->tag = tag;
}

void CancelAlarmsByTag(u32 tag)
{
    struct TimerAlarm *alarm, *next;
    u32 mask;

    if (!tag)
        return;
    mask = Arm9DisableIrqReturnPriorMask();
    for (alarm = AlarmQueue.head, next = alarm ? alarm->next : 0; alarm;
         alarm = next, next = alarm ? alarm->next : 0) {
        if (alarm->tag == tag)
            CancelAlarm(alarm);
    }
    Arm9RestoreIrqMask(mask);
}
