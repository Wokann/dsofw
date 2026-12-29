#include "wl_alarm.h"

int WlAlarmsReady(void);

void InitWlAlarms(void)
{
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    #define ALARM_DEVICE WL_DEVICE
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    struct WlDevice *device = WL_DEVICE;
#define ALARM_DEVICE device
#endif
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
