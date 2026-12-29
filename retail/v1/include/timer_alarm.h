#ifndef TIMER_ALARM_H
#define TIMER_ALARM_H

#include "timer.h"

typedef void (*AlarmHandler)(void *);

struct TimerAlarm {
    AlarmHandler handler;
    void *arg;
    u32 tag;
    u64 fire;
    struct TimerAlarm *prev, *next;
    u64 period;
    u64 start;
};

void InitAlarms(void);
void CreateAlarm(struct TimerAlarm *alarm);
void SetAlarm(struct TimerAlarm *alarm, u64 delay, AlarmHandler handler, void *arg);
void CancelAlarm(struct TimerAlarm *alarm);

#endif
