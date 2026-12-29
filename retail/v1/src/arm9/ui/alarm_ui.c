#include "text_chars.h"
#include "backlight.h"
#include "messages.h"
#include "ui_sound.h"
#include "input.h"
#include "dialog.h"
#include "alarm_ui.h"
#include "text_layouts.h"
#include "system_frame.h"
#include "ui_flags.h"
#include "utf16.h"

#define SUB_DISPLAY (*(volatile u32 *)0x04001000)
#define SUB_BLEND ((volatile u32 *)0x04001050)
#define SUB_ALPHA (*(volatile u16 *)0x04001052)
#define SUB_CONTROL (*(volatile u16 *)0x04001050)

enum {
    ALARM_TIME = 0x39, WAIT_TEXT = 0x5e, RING_TEXT = 0x5f,
    ELAPSED_TEXT = 0x60, DIGIT = TEXT_ALARM_DIGIT
};

void *ZeroBytes(void *dst, unsigned size);
void SetAlphaBlend(volatile u32 *control, unsigned first, unsigned second, unsigned eva, unsigned evb);
void StartVibration(int pattern, int playOnce);
void PauseVibration(void);
void ResumeVibration(void);
int IsSlot2ModulePresent(u8 mask);
void SetAlarmIndicator(int on);

static int DeadlineReached(const struct AlarmUi *ui)
{
    return ui->deadline.hour == ui->now.hour &&
           ui->deadline.minute == ui->now.minute &&
           ui->deadline.second == ui->now.second;
}

static void ScheduleAlarm(struct AlarmUi *ui, int minutes)
{
    ui->deadline = ui->now;
    if (ui->deadline.minute + minutes >= 60) {
        if (ui->deadline.hour == 23)
            ui->deadline.hour = 0;
        else
            ui->deadline.hour++;
        ui->deadline.minute += minutes - 60;
    } else {
        ui->deadline.minute += minutes;
    }
}

static void RestoreAlarmLight(struct AlarmUi *ui)
{
    if (GetFrameState()->backlightEnabled && !GetFrameState()->backlightOn)
    #if defined(NTR)
        SetBacklight(2, 1);
    #elif defined(USG)
        RestoreBacklight();
    #endif
    GetFrameState()->backlightOn = 1;
}

static void DimAlarmLight(struct AlarmUi *ui)
{
    if (GetFrameState()->backlightOn)
    #if defined(NTR)
        SetBacklight(2, 0);
    #elif (FW_REGION == INTL || FW_REGION == IQUE) && defined(USG)
        WritePowerRegister(4, 0);
    #elif FW_REGION == KOR
        if (HAS_LIGHT_LEVELS)
            WritePowerRegister(4, 0);
        else
            SetBacklight(2, 0);
    #endif
    GetFrameState()->backlightOn = 0;
}

static void UpdateAlarmLight(struct AlarmUi *ui)
{
    if (ui->idleFrames > 300)
        DimAlarmLight(ui);
    else
        ui->idleFrames++;
}

void UpdateElapsedTime(struct AlarmUi *ui)
{
    /* HHMM is followed by the formatted text. / 前四个字符暂存时、分。 */
    u16 buf[4 + 256];
    const u16 *text;
    int elapsed, digit, i;
    u16 *message;

    if (!ui->active)
        return;
    if (ui->now.second == 0) {
        if (!ui->textUpdated) {
            ZeroBytes(buf + 4, 256 * sizeof(u16));
            text = GetMessage(ELAPSED_TEXT);
            digit = 0;
            elapsed = ui->now.minute - ui->settings->minute +
                      (ui->now.hour - ui->settings->hour) * 60;
            if (ui->now.hour < ui->settings->hour)
                elapsed += 1440;
            WriteTwoDigits(buf, elapsed / 60);
            WriteTwoDigits(buf + 2, elapsed % 60);
            for (i = 0, message = buf + 4; text[i] && i < 256; i++) {
                if (text[i] == DIGIT)
                    message[i] = buf[digit++];
                else
                    message[i] = text[i];
            }
            DrawMessageText(&ui->text, buf + 4);
            ui->textUpdated = 1;
        }
    } else {
        ui->textUpdated = 0;
    }
}

void InitAlarmUi(struct AlarmUi *ui, unsigned normal, unsigned alarm)
{
    ui->settings = &USER_SETTINGS->alarm;
    ui->normalLayers = normal;
    ui->alarmLayers = alarm;
    ui->textUpdated = 1;
    ui->fadeFrame = 0;
    ui->idleFrames = 0;
    InitSoundHandle(&ui->sound);
}

int ConfirmAlarm(void *context, struct AlarmUi *ui)
{
    int result = 0;
    if (!DialogActive()) {
        result = ui->dismissed;
        DrawMessage(&ui->text, &TextLayouts.alarm, WAIT_TEXT);
        ui->state = ALARM_IDLE;
    } else if (!DialogClosing()) {
        if (DialogChoiceSelected(0)) {
            PlayUiSound(SFX_CONFIRM);
            CloseDialog();
            if (IsSlot2ModulePresent(1))
                ui->nextState = ALARM_VIBRATION;
            else
                ui->nextState = ALARM_ENTER;
        } else if (DialogChoiceSelected(1)) {
            PlayUiSound(SFX_CANCEL);
            ui->dismissed = 1;
            CloseDialog();
        }
    }
    return result;
}

void ChooseAlarmVibration(void *context, struct AlarmUi *ui)
{
    if (!DialogActive()) {
        ui->state = ALARM_IDLE;
        ui->nextState = ALARM_ENTER;
    } else if (!DialogClosing()) {
        if (DialogChoiceSelected(0)) {
            PlayUiSound(SFX_SELECT);
            ui->vibrate = 1;
            CloseDialog();
            ResumeVibration();
        } else if (DialogChoiceSelected(1)) {
            PlayUiSound(SFX_CANCEL);
            ui->vibrate = 0;
            CloseDialog();
            PauseVibration();
        }
    }
}

void EnterAlarmUi(struct AlarmUi *ui)
{
    if (!ui->fadeFrame) {
        SUB_DISPLAY = (SUB_DISPLAY & ~0x1f00) | ((ui->normalLayers | ui->alarmLayers) << 8);
        SetAlphaBlend(SUB_BLEND, ui->alarmLayers, ui->normalLayers, 0, 16);
        ui->fadeFrame++;
    } else if (ui->fadeFrame <= 15) {
        int alpha = ui->fadeFrame * 16 / 15;
        SUB_ALPHA = alpha | ((16 - alpha) << 8);
        ui->fadeFrame++;
    } else {
        ui->fadeFrame = 0;
        ui->state = ALARM_FADE_IN;
    }
}

void FadeInAlarm(struct AlarmUi *ui)
{
    if (!UiTransitionReady())
        return;
    if (!ui->fadeFrame) {
        SetAlphaBlend(SUB_BLEND, 16, ui->alarmLayers, 0, 16);
        ui->showing = 1;
        ui->fadeFrame++;
    } else if (ui->fadeFrame <= 15) {
        int alpha = ui->fadeFrame * 16 / 15;
        SUB_ALPHA = alpha | ((16 - alpha) << 8);
        ui->fadeFrame++;
    } else {
        ui->fadeFrame = 0;
        if (ui->active) {
            ui->ringing = 0;
            ui->state = ALARM_RUNNING;
        } else {
            SetWakeAlarm(ui);
            ui->state = ALARM_WAITING;
        }
    }
}

void WaitForAlarm(struct AlarmUi *ui)
{
    if (KeysPressed(0xcff) || TouchPressed()) {
        ScheduleAlarm(ui, 1);
        PlayUiSound(SFX_TAP);
        RestoreAlarmLight(ui);
        ui->state = ALARM_FADE_OUT;
        ui->fadeFrame = 0;
        ui->idleFrames = 0;
    } else {
        UpdateAlarmLight(ui);
        if (ui->now.hour == ui->settings->hour && ui->now.minute == ui->settings->minute) {
            ScheduleAlarm(ui, 1);
            SetAlarmIndicator(1);
            RestoreAlarmLight(ui);
            DrawMessage(&ui->text, &TextLayouts.alarm, RING_TEXT);
            ui->ringing = 1;
            ui->active = 1;
            ui->fadeFrame = 0;
            ui->idleFrames = 0;
            ui->state = ALARM_RUNNING;
            PlaySoundHandle(SFX_ALARM_RING, &ui->sound);
            StartVibration(2, 0);
            SignalWakeAlarm();
        }
    }
}

/* Repeat one minute on, five off, for at most an hour.
 * 每次响铃一分钟，间隔五分钟，满一小时结束。 */
void UpdateRingingAlarm(struct AlarmUi *ui)
{
    int now = ui->now.minute + ui->now.hour * 60;
    int start = ui->settings->minute + ui->settings->hour * 60;

    if (ui->now.hour < ui->settings->hour)
        now += 1440;
    if (KeysPressed(0xcff) || TouchPressed()) {
        ScheduleAlarm(ui, 1);
        RestoreAlarmLight(ui);
        StopSoundHandle(&ui->sound);
        StopVibration();
        ui->fadeFrame = 0;
        ui->idleFrames = 0;
        ui->state = ALARM_FADE_OUT;
        PlayUiSound(SFX_TAP);
    } else if (now >= start + 60) {
        ui->fadeFrame = 0;
        ui->idleFrames = 0;
        ui->active = 0;
        ui->state = ALARM_WAITING;
        DrawMessage(&ui->text, &TextLayouts.alarm, WAIT_TEXT);
        SetAlarmIndicator(0);
        StopSoundHandle(&ui->sound);
        StopVibration();
        AcknowledgeWakeAlarm();
        SetWakeAlarm(ui);
    } else if (ui->ringing) {
        if (DeadlineReached(ui)) {
            ScheduleAlarm(ui, 5);
            ui->fadeFrame = 0;
            ui->idleFrames = 0;
            ui->ringing = 0;
            StopSoundHandle(&ui->sound);
            StopVibration();
        }
    } else {
        UpdateAlarmLight(ui);
        if (DeadlineReached(ui)) {
            ScheduleAlarm(ui, 1);
            ui->fadeFrame = 0;
            ui->idleFrames = 0;
            ui->ringing = 1;
            RestoreAlarmLight(ui);
            PlaySoundHandle(SFX_ALARM_RING, &ui->sound);
            StartVibration(2, 0);
        }
    }
}

void FadeOutAlarm(struct AlarmUi *ui)
{
    if (!ui->fadeFrame) {
        SetAlphaBlend(SUB_BLEND, 16, ui->alarmLayers, 16, 0);
        ui->fadeFrame++;
    } else if (ui->fadeFrame <= 15) {
        int alpha = ui->fadeFrame * 16 / 15;
        SUB_ALPHA = (16 - alpha) | (alpha << 8);
        ui->fadeFrame++;
    } else {
        ui->fadeFrame = 0;
        ui->showing = 0;
        ShowDialog(0x38, 1);
        SetUiFlag0();
        ui->state = ALARM_PROMPT;
    }
}

int ConfirmStopAlarm(void *context, struct AlarmUi *ui)
{
    int result = 0;
    SetAlphaBlend(SUB_BLEND, 16, ui->alarmLayers, 16, 0);
    if (!DialogActive()) {
        result = ui->dismissed;
        ui->fadeFrame = 0;
        ui->idleFrames = 0;
        ui->state = ALARM_IDLE;
    } else if (!DialogClosing()) {
        if (DialogChoiceSelected(0)) {
            PlayUiSound(SFX_CONFIRM);
            CloseDialog();
            SetAlarmDisplay(0);
            ui->dismissed = 1;
            ui->nextState = ALARM_LEAVE;
            ClearWakeAlarm();
            StopVibration();
        } else if (DialogChoiceSelected(1)) {
            ui->idleFrames = 0;
            ScheduleAlarm(ui, 5);
            PlayUiSound(SFX_CANCEL);
            CloseDialog();
            ui->nextState = ALARM_FADE_IN;
        } else if (DeadlineReached(ui)) {
            ui->idleFrames = 0;
            ScheduleAlarm(ui, 5);
            CloseDialog();
            ui->nextState = ALARM_FADE_IN;
        }
    }
    return result;
}

void LeaveAlarmUi(struct AlarmUi *ui)
{
    if (!ui->fadeFrame) {
        SetAlphaBlend(SUB_BLEND, ui->alarmLayers, ui->normalLayers, 16, 0);
        ui->fadeFrame++;
    } else if (ui->fadeFrame <= 15) {
        int alpha = ui->fadeFrame * 16 / 15;
        SUB_ALPHA = (16 - alpha) | (alpha << 8);
        ui->fadeFrame++;
    } else {
        ui->fadeFrame = 0;
        ui->active = 0;
        ui->textUpdated = 1;
        SUB_DISPLAY = (SUB_DISPLAY & ~0x1f00) | (ui->normalLayers << 8);
        SUB_CONTROL = 0;
        SetUiFlag0();
        ui->state = ALARM_IDLE;
    }
}

void ShowAlarmTime(struct AlarmUi *ui)
{
    u16 digits[4];
    u16 message[256];
    const u16 *text;
    int i, digit = 0;

    ZeroBytes(message, sizeof(message));
    text = GetMessage(ALARM_TIME);
    WriteTwoDigits(digits, ui->settings->hour);
    WriteTwoDigits(digits + 2, ui->settings->minute);
    /* Each language uses four markers for HH and MM.
     * 各语言模板用四个占位符依次填入小时和分钟。 */
    for (i = 0; text[i] && i < 256; i++) {
        if (text[i] == DIGIT)
            message[i] = digits[digit++];
        else
            message[i] = text[i];
    }
    ShowDialogText(ALARM_TIME, 1, message);
}
