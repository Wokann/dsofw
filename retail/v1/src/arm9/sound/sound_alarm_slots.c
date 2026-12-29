#include "sound_alarm_slots.h"

struct AlarmSlot {
    AlarmHandler handler;
    void *arg;
    unsigned char generation;
};

static struct AlarmSlot SoundAlarmSlots[ALARM_COUNT];

void ClearAlarmHandlers(void)
{
    int i;

    for (i = 0; i < ALARM_COUNT; i++) {
        SoundAlarmSlots[i].handler = 0;
        SoundAlarmSlots[i].arg = 0;
        SoundAlarmSlots[i].generation = 0;
    }
}

void InvalidateAlarmHandler(u32 index)
{
    struct AlarmSlot *slot = &SoundAlarmSlots[index];

    slot->generation++;
}

u32 InstallAlarmHandler(u32 index, AlarmHandler handler, void *arg)
{
    struct AlarmSlot *slot = &SoundAlarmSlots[index];

    slot->handler = handler;
    slot->arg = arg;
    slot->generation++;
    return slot->generation;
}

void DispatchSoundAlarm(int data)
{
    struct AlarmSlot *slot = &SoundAlarmSlots[data & 0xff];

    if (((data >> 8) & 0xff) == slot->generation && slot->handler)
        slot->handler(slot->arg);
}
