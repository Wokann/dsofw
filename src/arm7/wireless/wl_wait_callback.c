#include "wl_alarm.h"

#if FW_REGION == INTL && FW_INTL_VERSION < 3
u32 WlWaitDivideUs(u32 value, u32 divisor);

void WaitWlUs(u32 us);
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
u32 WlWaitDivideUs(u32 value, u32 divisor);

void WaitWlUsWithCallback(u32 us, AlarmHandler handler)
{
    volatile int pending = 1;

    SetRadioAckAlarm(&WL_DEVICE->timeout, WlWaitDivideUs(us * WL_CLOCK_KHZ / WL_TIMER_DIV, 1000),
                     handler, (void *)&pending);
    while (pending) {
    }
}

void WaitWlUs(u32 us);
#endif
