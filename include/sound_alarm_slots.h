#ifndef SOUND_ALARM_SLOTS_H
#define SOUND_ALARM_SLOTS_H

#include "sound_shared.h"

enum { ALARM_COUNT = 8 };
typedef void (*AlarmHandler)(void *);

void ClearAlarmHandlers(void);
u32 InstallAlarmHandler(u32 index, AlarmHandler handler, void *arg);
void InvalidateAlarmHandler(u32 index);
void DispatchSoundAlarm(int data);

#endif
