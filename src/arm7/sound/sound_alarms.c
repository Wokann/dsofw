#include "pxi_fifo.h"
#include "arm7_alarm.h"
#include "sound_driver.h"


static void NotifySoundAlarm(void *arg);

void InitSoundAlarms(void)
{
    int i;

    for (i = 0; i < 8; i++) {
        SoundState.alarms[i].active = 0;
        SoundState.alarms[i].generation = 0;
    }
}

void ConfigureSoundAlarm(int id, u64 delay, u64 period, unsigned generation)
{
    struct SoundAlarm *alarm = &SoundState.alarms[id];

    if (alarm->active) {
        Arm7CancelAlarm(&alarm->timer);
        alarm->active = 0;
    }
    alarm->delay = delay;
    alarm->period = period;
    alarm->generation = generation;
}

void StartSoundAlarm(int id)
{
    struct SoundAlarm *alarm = &SoundState.alarms[id];
    u64 delay, period;
    void *message;

    if (alarm->active) {
        Arm7CancelAlarm(&alarm->timer);
        alarm->active = 0;
    }
    delay = alarm->delay;
    period = alarm->period;
    /* ARM9 ignores callbacks from older generations. / ARM9 根据代号忽略已失效的回调。 */
    message = (void *)((alarm->generation << 8) | id);
    Arm7CreateAlarm(&alarm->timer);
    if (period == 0)
        Arm7SetAlarm(&alarm->timer, delay, NotifySoundAlarm, message);
    else
        Arm7SetPeriodicAlarm(&alarm->timer, delay + Arm7GetTick(), period,
                             NotifySoundAlarm, message);
    alarm->active = 1;
}

void StopSoundAlarm(int id)
{
    struct SoundAlarm *alarm = &SoundState.alarms[id];

    if (alarm->active) {
        Arm7CancelAlarm(&alarm->timer);
        alarm->generation++;
        alarm->active = 0;
    }
}

static void NotifySoundAlarm(void *arg)
{
    while (Arm7SendPxiWord(7, (u32)arg, 0) < 0) {}
}
