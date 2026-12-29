#include "wl_alarm.h"

int WlAlarmsReady(void);

void InitWlAlarms(void)
{
    #define ALARM_DEVICE WL_DEVICE
    if (WlAlarmsReady()) {
        CreateRadioAlarm(&ALARM_DEVICE->periodicAlarm);
        CreateRadioAlarm(&ALARM_DEVICE->timeout);
    } else {
        ALARM_DEVICE->settings.initErrors |= 0x40;
    }
#undef ALARM_DEVICE
}

void FinishWlWait(void *arg)
{
    *(volatile int *)arg = 0;
}
