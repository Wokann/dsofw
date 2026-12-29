#ifndef ALARM_UI_H
#define ALARM_UI_H

#include "ui_sound.h"
#include "message_box.h"
#include "rtc.h"
#include "user_settings.h"

enum AlarmState {
    ALARM_IDLE, ALARM_CONFIRM, ALARM_VIBRATION, ALARM_ENTER, ALARM_FADE_IN,
    ALARM_WAITING, ALARM_RUNNING, ALARM_FADE_OUT, ALARM_PROMPT, ALARM_LEAVE
};

struct AlarmUi {
    int fadeFrame, idleFrames;
    unsigned normalLayers, alarmLayers;
    const struct AlarmSettings *settings;
    struct Time now, deadline;
    struct SoundHandle sound;
    int state, nextState;
    u32 vibrate : 1;
    u32 showing : 1;
    u32 active : 1;
    u32 ringing : 1;
    u32 textUpdated : 1;
    u32 dismissed : 1;
    struct MessageBox text;
};

void InitAlarmUi(struct AlarmUi *ui, unsigned normal, unsigned alarm);
void SetAlarmDisplay(int mode);
int SetWakeAlarm(const struct AlarmUi *ui);
void SignalWakeAlarm(void);
void AcknowledgeWakeAlarm(void);
void ClearWakeAlarm(void);

void UpdateElapsedTime(struct AlarmUi *ui);
void ShowAlarmTime(struct AlarmUi *ui);
int ConfirmAlarm(void *context, struct AlarmUi *ui);
void ChooseAlarmVibration(void *context, struct AlarmUi *ui);
void EnterAlarmUi(struct AlarmUi *ui);
void FadeInAlarm(struct AlarmUi *ui);
void WaitForAlarm(struct AlarmUi *ui);
void UpdateRingingAlarm(struct AlarmUi *ui);
void FadeOutAlarm(struct AlarmUi *ui);
int ConfirmStopAlarm(void *context, struct AlarmUi *ui);
void LeaveAlarmUi(struct AlarmUi *ui);

#endif
