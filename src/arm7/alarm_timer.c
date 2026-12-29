#include "types.h"
#include "arm7_alarm.h"
#include "arm7_irq.h"

struct TimerAlarmQueue Arm7AlarmQueue;
static u16 Arm7AlarmInitialized;

void Arm7AlarmInterrupt(void *arg);

void Arm7ProgramAlarmTimer(struct TimerAlarm *alarm)
{
    u64 now = Arm7GetTick();
    s64 delay;

    TIMER1_CONTROL = 0;
    delay = alarm->fire - now;
    Arm7SetTimerCallback(1, Arm7AlarmInterrupt, 0);
    /* Retry overdue alarms promptly and recheck long delays after a full timer cycle.
     * 已到期的任务尽快触发，超出计时范围的任务等待一整轮再检查。 */
    TIMER1_DATA = delay < 0 ? 0xfffe : delay < 0x10000 ? (u16)~delay : 0;
    TIMER1_CONTROL = TIMER_IRQ_DIV64;
    Arm7EnableIrqMask(IRQ_TIMER1);
}

void Arm7InitAlarms(void)
{
    if (Arm7AlarmInitialized)
        return;
    Arm7AlarmInitialized = 1;
    Arm7ReserveTimer(1);
    Arm7AlarmQueue.head = 0;
    Arm7AlarmQueue.tail = 0;
    Arm7DisableIrqMask(IRQ_TIMER1);
}

int Arm7AlarmsReady(void)
{
    return Arm7AlarmInitialized;
}

void Arm7CreateAlarm(struct TimerAlarm *alarm)
{
    alarm->handler = 0;
    alarm->tag = 0;
}
