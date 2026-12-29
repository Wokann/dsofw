#include "wl_alarm.h"

int WlWaitDivideMs(int value, int divisor);

void WaitWlMs(int ms)
{
    volatile int pending = 1;

    SetRadioAckAlarm(&WL_DEVICE->timeout, WlWaitDivideMs(ms * WL_CLOCK_KHZ, WL_TIMER_DIV),
                     FinishWlWait, (void *)&pending);
    while (pending) {
    }
}
