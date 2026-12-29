#include "wl_alarm.h"

u32 WlWaitDivideUs(u32 value, u32 divisor);

void WaitWlUs(u32 us)
{
    volatile int pending = 1;

    SetRadioAckAlarm(&WL_DEVICE->timeout, WlWaitDivideUs(us * WL_CLOCK_KHZ / WL_TIMER_DIV, 1000),
                     FinishWlWait, (void *)&pending);
    while (pending) {
    }
}
