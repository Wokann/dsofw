#include "wl_alarm.h"

u32 WlTimeoutDivide(u32 ticks, u32 divisor);

void SetWlTimeoutUs(u32 us, AlarmHandler handler)
{
    CancelWlTimeout();
    SetRadioAckAlarm(&WL_DEVICE->timeout, WlTimeoutDivide(us * WL_CLOCK_KHZ / WL_TIMER_DIV, 1000),
                     handler, 0);
}

void CancelWlTimeout(void)
{
    Arm7CancelAlarm(&WL_DEVICE->timeout);
}
