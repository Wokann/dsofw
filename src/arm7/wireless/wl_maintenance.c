#include "wl_task_call.h"
#include "wl_alarm.h"

u64 ReadWlTick(void);
void SetWlPeriodicAlarm(struct TimerAlarm *alarm, u64 start, u64 period,
                        AlarmHandler callback, void *arg);

void StartWlMaintenance(u32 period, AlarmHandler handler)
{
    u64 start;

    CancelRadioAckAlarm(&WL_DEVICE->periodicAlarm);
    /* Convert milliseconds to timer ticks. / 将毫秒换算为定时器计数。 */
    period = period * WL_CLOCK_KHZ / WL_TIMER_DIV;
    start = ReadWlTick() + period;
    SetWlPeriodicAlarm(&WL_DEVICE->periodicAlarm, start, period, handler, 0);
}

void StopWlMaintenance(void)
{
    Arm7CancelAlarm(&WL_DEVICE->periodicAlarm);
}

void OnWlMaintenance(void *arg)
{
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    WL_DEVICE->link.maintenanceTicks++;
    ScheduleWlTask(1, WL_AGE_PEERS);
    ScheduleWlTask(2, 18);
    ScheduleWlTask(1, 17);
    if (WL_DEVICE->buffers.replies.count)
        ScheduleWlTask(2, WL_FLUSH);
    if (WL_DEVICE->link.errorFlags)
        ScheduleWlTask(2, 21);
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    struct WlDevice *device = WL_DEVICE;

    device->link.maintenanceTicks = 1 + (u32)device->link.maintenanceTicks;
    ScheduleWlTask(1, WL_AGE_PEERS);
    ScheduleWlTask(2, 18);
    ScheduleWlTask(1, 17);
    if (device->buffers.replies.count)
        ScheduleWlTask(2, WL_FLUSH);
    if (device->link.errorFlags)
        ScheduleWlTask(2, 21);
#endif
}

void SetWlTimeoutMs(u32 ms, AlarmHandler handler)
{
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    CancelWlTimeout();
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    CancelRadioAckAlarm(&WL_DEVICE->timeout);
#endif
    SetRadioAckAlarm(&WL_DEVICE->timeout, ms * WL_CLOCK_KHZ / WL_TIMER_DIV, handler, 0);
}
