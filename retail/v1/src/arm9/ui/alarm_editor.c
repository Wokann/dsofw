#include "nitro/mi.h"
#include "backlight.h"
#include "alarm_ui.h"
#include "lid.h"
#include "ui_sound.h"
#include "boot_shared.h"
#include "button_layouts.h"
#include "cell_layouts.h"
#include "dialog.h"
#include "editor_slide.h"
#include "message_box.h"
#include "messages.h"
#include "rtc.h"
#include "settings_pages.h"
#include "system_frame.h"
#include "text_layouts.h"
#include "ui_controls.h"
#include "ui_flags.h"
#include "user_settings.h"

#define SUB_DISPLAY (*(volatile u32 *)0x04001000)
#define SUB_BLEND ((volatile u32 *)0x04001050)

enum { HOUR, MINUTE };
enum { RIGHT = 16, LEFT = 32, UP = 64, DOWN = 128, KEY_X = 1024 };

#define SUB_BG1 (*(volatile u16 *)0x0400100a)
#define SUB_BG1_SCROLL (*(volatile u32 *)0x04001014)

static const int AlarmDigitCells[] = { 2, 1, 3, 4, 5, 6, 7, 9, 8, 10 };
static const short AlarmHourX[] = { 64, 87 };
static const short AlarmMinuteX[] = { 144, 167 };

static struct {
    int frame, waiting, selected;
    struct EditorSlide slide;
    int phase;
    int palette[4];
    int buttonY, hideButton;
    struct AlarmSettings settings;
    struct AlarmUi alarm;
    struct TouchButtons buttons;
    int showArrows;
    struct MessageBox labels[2], enableLabel;
} AlarmMenu;

/* This word lies outside the block cleared by InitAlarmMenu.
 * 初始化清零从下一字开始，此处用途待核。 */
u32 AlarmEditorUnknown;

void SetAlphaBlend(volatile u32 *control, unsigned first, unsigned second, unsigned eva, unsigned evb);
void SaveUserSettings(struct UserSettings *settings);
void ReadCurrentTime(struct Time *time);
void Arm9SwiCpuSet(const void *src, void *dst, u32 mode);
void SetSetupDialogDrawing(int enabled);

void MenuOnLidOpened(void)
{
    AlarmMenu.alarm.idleFrames = 0;
    if (GetFrameState()->backlightEnabled) {
        if (!GetFrameState()->backlightOn)
        #if defined(NTR)
            SetBacklight(2, 1);
        #elif defined(USG)
            RestoreBacklight();
        #endif
        GetFrameState()->backlightOn = 1;
    }
}

static void SaveAlarm(const struct AlarmSettings *settings)
{
    BOOT_SHARED->settingsInvalid = 0;
    Arm9SwiCpuSet(settings, &USER_SETTINGS->alarm, sizeof(*settings) / 2);
    SaveUserSettings(USER_SETTINGS);
}

static void RestoreAlarmChoices(void)
{
    SetDialogChoiceText(31, 0);
    SetDialogChoiceText(39, 1);
    AlarmMenu.hideButton = 0;
}

static void SlideAlarmButton(void)
{
    switch (AlarmMenu.hideButton) {
    case 0:
        if (AlarmMenu.buttonY < 0)
            AlarmMenu.buttonY += 2;
        break;
    case 1:
        if (AlarmMenu.buttonY > -48)
            AlarmMenu.buttonY -= 2;
        break;
    }
}

static void DrawAlarmEditor(void)
{
    int hour[2], minute[2], i, palette, y;
    struct SpriteList *sprites = GetSubSpriteList();

    y = AlarmMenu.slide.offset >> 12;
    palette = GetButtonPalette(&AlarmMenu.buttons, 6);
    DrawMessageSprites(&AlarmMenu.enableLabel, 0, AlarmMenu.buttonY, 0, 0);
    DrawCellPalette(sprites, &MenuCells, &CellLayouts.alarmEditor, 19, 0, AlarmMenu.buttonY, palette);
    DrawDialogChoices();
    DrawDialogPanel();

    hour[0] = AlarmMenu.settings.hour / 10;
    hour[1] = AlarmMenu.settings.hour % 10;
    minute[0] = AlarmMenu.settings.minute / 10;
    minute[1] = AlarmMenu.settings.minute % 10;

    if (AlarmMenu.alarm.showing) {
        DrawMessageSprites(&AlarmMenu.alarm.text, 0, 0, 0, 1);
        DrawFixedCell(sprites, &MenuCells, &CellLayouts.alarm, 0);
    }

    palette = AlarmMenu.selected == HOUR ? 15 : 2;
    for (i = 0; i < 2; i++)
        DrawCellEx(GetSubSpriteList(), &MenuCells, &CellLayouts.alarmEditor,
                   AlarmDigitCells[hour[i]], AlarmHourX[i], y, palette, 1, 3);
    DrawCellEx(GetSubSpriteList(), &MenuCells, &CellLayouts.alarmEditor,
               15, 0, y, palette, 1, 3);

    palette = AlarmMenu.selected == MINUTE ? 15 : 2;
    for (i = 0; i < 2; i++)
        DrawCellEx(GetSubSpriteList(), &MenuCells, &CellLayouts.alarmEditor,
                   AlarmDigitCells[minute[i]], AlarmMinuteX[i], y, palette, 1, 3);
    DrawCellEx(GetSubSpriteList(), &MenuCells, &CellLayouts.alarmEditor,
               16, 0, y, palette, 1, 3);

    if (AlarmMenu.showArrows) {
        DrawCellEx(GetSubSpriteList(), &MenuCells, &CellLayouts.alarmEditor,
                   13, 0, y + AlarmMenu.slide.gap, AlarmMenu.palette[0], 1, 3);
        DrawCellEx(GetSubSpriteList(), &MenuCells, &CellLayouts.alarmEditor,
                   14, 0, y - AlarmMenu.slide.gap, AlarmMenu.palette[1], 1, 3);
        DrawCellEx(GetSubSpriteList(), &MenuCells, &CellLayouts.alarmEditor,
                   11, 0, y + AlarmMenu.slide.gap, AlarmMenu.palette[2], 1, 3);
        DrawCellEx(GetSubSpriteList(), &MenuCells, &CellLayouts.alarmEditor,
                   12, 0, y - AlarmMenu.slide.gap, AlarmMenu.palette[3], 1, 3);
    }
    DrawCellModePriority(GetSubSpriteList(), &MenuCells, &CellLayouts.alarmEditor, 17, 0, y, 1, 3);
    DrawCellModePriority(GetSubSpriteList(), &MenuCells, &CellLayouts.alarmEditor, 18, 0, y, 1, 3);
    DrawCellModePriority(GetSubSpriteList(), &MenuCells, &CellLayouts.alarmEditor, 0, 0, y, 1, 3);
    DrawMessageSprites(&AlarmMenu.labels[HOUR], 0, y, 3, 1);
    DrawMessageSprites(&AlarmMenu.labels[MINUTE], 0, y, 3, 1);
}

static int EditAlarm(struct TouchButtons *buttons)
{
    int page = PAGE_NONE;
    u16 hourKeys = 0, minuteKeys = 0;
    int previous = AlarmMenu.selected;

    if (AlarmMenu.alarm.nextState == ALARM_VIBRATION) {
        AlarmMenu.alarm.nextState = ALARM_IDLE;
        AlarmMenu.alarm.state = ALARM_VIBRATION;
        ShowDialog(58, 1);
    } else if (AlarmMenu.alarm.nextState == ALARM_ENTER) {
        ClearUiFlag0();
        AlarmMenu.hideButton = 1;
        SetAlarmDisplay(1);
        AlarmMenu.alarm.nextState = ALARM_IDLE;
        AlarmMenu.alarm.state = ALARM_ENTER;
    } else if (AlarmMenu.alarm.nextState == ALARM_FADE_IN) {
        ClearUiFlag0();
        AlarmMenu.hideButton = 1;
        AlarmMenu.alarm.nextState = ALARM_IDLE;
        AlarmMenu.alarm.state = ALARM_FADE_IN;
    } else if (AlarmMenu.alarm.nextState == ALARM_LEAVE) {
        AlarmMenu.alarm.nextState = ALARM_IDLE;
        AlarmMenu.alarm.state = ALARM_LEAVE;
    } else if (AlarmMenu.alarm.nextState == ALARM_RUNNING) {
        ClearUiFlag0();
        AlarmMenu.hideButton = 1;
        AlarmMenu.alarm.nextState = ALARM_IDLE;
        AlarmMenu.alarm.state = ALARM_RUNNING;
    } else if ((AlarmMenu.alarm.nextState == ALARM_CONFIRM ||
               CheckButtonRelease(&AlarmMenu.buttons, 6) || KeysPressed(KEY_X))
        #if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
               && !AlarmMenu.hideButton && AlarmMenu.buttonY == 0
        #endif
               ) {
        /* X saves the time before the prompt to turn the alarm on.
         * 按 X 或松开启用按钮时，先保存时间再询问是否启用。 */
        SaveAlarm(&AlarmMenu.settings);
        AlarmMenu.hideButton = 1;
        AlarmMenu.alarm.dismissed = 0;
        AlarmMenu.alarm.nextState = ALARM_IDLE;
        AlarmMenu.alarm.state = ALARM_CONFIRM;
        ShowAlarmTime(&AlarmMenu.alarm);
        SetDialogChoiceText(37, 0);
        SetDialogChoiceText(41, 1);
        PlayUiSound(SFX_ALARM_SETUP);
    }

    switch (AlarmMenu.selected) {
    case HOUR: hourKeys = 0xffff; break;
    case MINUTE: minuteKeys = 0xffff; break;
    }

    if (EditorButtonRepeats(buttons, 2, hourKeys & UP)) {
        if (AlarmMenu.settings.hour == 23)
            AlarmMenu.settings.hour = 0;
        else
            AlarmMenu.settings.hour++;
        AlarmMenu.selected = HOUR;
        PlayUiSound(SFX_INCREMENT);
    } else if (EditorButtonRepeats(buttons, 3, hourKeys & DOWN)) {
        if (AlarmMenu.settings.hour == 0)
            AlarmMenu.settings.hour = 23;
        else
            AlarmMenu.settings.hour--;
        AlarmMenu.selected = HOUR;
        PlayUiSound(SFX_DECREMENT);
    } else if (EditorButtonRepeats(buttons, 0, minuteKeys & UP)) {
        if (AlarmMenu.settings.minute == 59)
            AlarmMenu.settings.minute = 0;
        else
            AlarmMenu.settings.minute++;
        AlarmMenu.selected = MINUTE;
        PlayUiSound(SFX_INCREMENT);
    } else if (EditorButtonRepeats(buttons, 1, minuteKeys & DOWN)) {
        if (AlarmMenu.settings.minute == 0)
            AlarmMenu.settings.minute = 59;
        else
            AlarmMenu.settings.minute--;
        AlarmMenu.selected = MINUTE;
        PlayUiSound(SFX_DECREMENT);
    } else if (CheckButtonPress(buttons, 4) || KeysPressed(LEFT)) {
        AlarmMenu.selected = HOUR;
    } else if (CheckButtonPress(buttons, 5) || KeysPressed(RIGHT)) {
        AlarmMenu.selected = MINUTE;
    }
    if (previous != AlarmMenu.selected)
        PlayUiSound(SFX_FOCUS);
    AlarmMenu.palette[0] = EditorButtonPalette(buttons, 2, hourKeys & UP);
    AlarmMenu.palette[1] = EditorButtonPalette(buttons, 3, hourKeys & DOWN);
    AlarmMenu.palette[2] = EditorButtonPalette(buttons, 0, minuteKeys & UP);
    AlarmMenu.palette[3] = EditorButtonPalette(buttons, 1, minuteKeys & DOWN);

    if (AlarmMenu.alarm.state == ALARM_IDLE) {
        if (DialogChoiceSelected(0)) {
            SaveAlarm(&AlarmMenu.settings);
            ShowDialog(75, 0);
            AlarmMenu.waiting = 1;
        #if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
            AlarmMenu.hideButton = 1;
        #endif
            PlayUiSound(SFX_CONFIRM);
            HideFirstChoice();
            HideSecondChoice();
        } else if (DialogChoiceSelected(1)) {
            PlayUiSound(SFX_CANCEL);
            page = PAGE_SETTINGS;
        }
    }
    return page;
}

static enum SettingsPage AfterAlarmSaved(void)
{
    return DialogActive() ? PAGE_NONE : PAGE_SETTINGS;
}

void InitAlarmMenu(void)
{
    volatile u32 clear = 0;
    struct TextContext *context;

    MIi_CpuClearFast(clear, &AlarmMenu, sizeof(AlarmMenu));
    AlarmMenu.settings = USER_SETTINGS->alarm;
    InitAlarmUi(&AlarmMenu.alarm, 17, 2);
    AlarmMenu.palette[0] = 2;
    AlarmMenu.palette[1] = 2;
    AlarmMenu.palette[2] = 2;
    AlarmMenu.palette[3] = 2;
    InitEditorSlide(&AlarmMenu.slide);
    AlarmMenu.buttonY = -48;
    SUB_BG1 = (SUB_BG1 & 0x43) | 0x810;
    SUB_BG1_SCROLL = 0;
    SUB_BG1 &= ~3;
    SUB_DISPLAY = (SUB_DISPLAY & ~0x1f00) | 0x1100;
    SetAlphaBlend(SUB_BLEND, 0, 1, 0, 16);
    context = ResetSubTextContext();
    InitMessageBox(context, &AlarmMenu.alarm.text, &TextLayouts.alarm, 97);
    InitMessageBox(context, &AlarmMenu.labels[HOUR], &TextLayouts.alarmEditor, 20);
    InitMessageBox(context, &AlarmMenu.labels[MINUTE], &TextLayouts.alarmEditor, 21);
    InitMessageBox(context, &AlarmMenu.enableLabel, &TextLayouts.alarmEditor, 19);
    SetSetupDialogDrawing(0);
    ResetTouchButtons(&AlarmMenu.buttons);
    SetKeyRepeatMask(UP | DOWN);
    SetLidOpenedCallback(MenuOnLidOpened);
    SetDialogChoiceText(31, 0);
    SetDialogChoiceText(39, 1);
}

int ShowAlarmMenu(void)
{
    int done = 0;

    switch (AlarmMenu.phase) {
    case 0:
        if (SlideEditorIn(&AlarmMenu.slide, &AlarmMenu.frame)) {
            AlarmMenu.frame = 0;
            AlarmMenu.showArrows = 1;
            AlarmMenu.phase = 1;
        }
        break;
    case 1:
        if (CloseEditorGap(&AlarmMenu.slide)) {
            EnableChoiceInput();
            done = 1;
        }
        break;
    }
    SlideAlarmButton();
    DrawAlarmEditor();
    return done;
}

int UpdateAlarmMenu(void)
{
    int page = PAGE_NONE;

    UpdateTouchButtons(&AlarmMenu.buttons, &ButtonLayouts.alarmEditor);
    ReadCurrentTime(&AlarmMenu.alarm.now);
    switch (AlarmMenu.alarm.state) {
    case ALARM_IDLE:
        switch (AlarmMenu.waiting) {
        case 0: page = EditAlarm(&AlarmMenu.buttons); break;
        case 1: page = AfterAlarmSaved(); break;
        }
        break;
    case ALARM_CONFIRM:
        if (ConfirmAlarm(&AlarmMenu.buttons, &AlarmMenu.alarm))
            RestoreAlarmChoices();
        break;
    case ALARM_VIBRATION: ChooseAlarmVibration(&AlarmMenu.buttons, &AlarmMenu.alarm); break;
    case ALARM_ENTER: EnterAlarmUi(&AlarmMenu.alarm); break;
    case ALARM_FADE_IN: FadeInAlarm(&AlarmMenu.alarm); break;
    case ALARM_WAITING: WaitForAlarm(&AlarmMenu.alarm); break;
    case ALARM_RUNNING: UpdateRingingAlarm(&AlarmMenu.alarm); break;
    case ALARM_FADE_OUT: FadeOutAlarm(&AlarmMenu.alarm); break;
    case ALARM_LEAVE: LeaveAlarmUi(&AlarmMenu.alarm); break;
    case ALARM_PROMPT:
        if (ConfirmStopAlarm(&AlarmMenu.buttons, &AlarmMenu.alarm))
            RestoreAlarmChoices();
        break;
    }
    if (page) {
        SetAlphaBlend(SUB_BLEND, 0, 1, 16, 0);
        DisableChoiceInput();
        AlarmMenu.hideButton = 1;
    }
    UpdateElapsedTime(&AlarmMenu.alarm);
    SlideAlarmButton();
    DrawAlarmEditor();
    return page;
}

int HideAlarmMenu(void)
{
    int done = SlideEditorOut(&AlarmMenu.slide, &AlarmMenu.frame);
    SlideAlarmButton();
    DrawAlarmEditor();
    if (done)
        SetSetupDialogDrawing(1);
    return done;
}
