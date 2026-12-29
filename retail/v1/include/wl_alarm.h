#ifndef WL_ALARM_H
#define WL_ALARM_H

#include "wl_device.h"
#include "arm7_alarm.h"

enum { WL_CLOCK_KHZ = 33514, WL_TIMER_DIV = 64 };

void SetRadioAckAlarm(struct TimerAlarm *alarm, u64 delay, AlarmHandler handler, void *arg);
void CancelRadioAckAlarm(struct TimerAlarm *alarm);
void CreateRadioAlarm(struct TimerAlarm *alarm);

void InitWlAlarms(void);
void CancelWlTimeout(void);
void SetWlTimeoutUs(u32 us, AlarmHandler handler);
void SetWlTimeoutMs(u32 ms, AlarmHandler handler);
void StartWlMaintenance(u32 period, AlarmHandler handler);
void StopWlMaintenance(void);
void OnWlMaintenance(void *arg);
void WaitWlUs(u32 us);
void WaitWlMs(int ms);
void FinishWlWait(void *arg);

#endif
