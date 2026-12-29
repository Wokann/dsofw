#ifndef ARM7_ALARM_H
#define ARM7_ALARM_H

#include "timer_alarm.h"

struct TimerAlarmQueue {
    struct TimerAlarm *head, *tail;
};

extern struct TimerAlarmQueue Arm7AlarmQueue;

void Arm7InitAlarms(void);
int Arm7AlarmsReady(void);
void Arm7ProgramAlarmTimer(struct TimerAlarm *alarm);
void Arm7CancelAlarm(struct TimerAlarm *alarm);
void Arm7CreateAlarm(struct TimerAlarm *alarm);
void Arm7SetAlarm(struct TimerAlarm *alarm, u64 delay, AlarmHandler callback, void *arg);
void Arm7SetPeriodicAlarm(struct TimerAlarm *alarm, u64 start, u64 period,
                          AlarmHandler callback, void *arg);
void Arm7ReserveTimer(unsigned timer);
void Arm7InitTick(void);
int Arm7TickReady(void);
u64 Arm7GetTick(void);

#endif
