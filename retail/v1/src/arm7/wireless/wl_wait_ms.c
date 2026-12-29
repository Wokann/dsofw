#include "wl_alarm.h"

#if FW_REGION == INTL && FW_INTL_VERSION < 3
int WlWaitDivideMs(int value, int divisor);

void WaitWlMs(int ms)
{
    volatile int pending = 1;

    SetRadioAckAlarm(&WL_DEVICE->timeout, WlWaitDivideMs(ms * WL_CLOCK_KHZ, WL_TIMER_DIV),
                     FinishWlWait, (void *)&pending);
    while (pending) {
    }
}
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
void WaitWlMs(int ms)
{
    WaitWlUs(ms * 1000);
}
#endif
