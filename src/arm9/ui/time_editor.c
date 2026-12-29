#include "nitro/mi.h"
#include "boot_shared.h"
#include "ui_sound.h"
#include "button_layouts.h"
#include "cell_layouts.h"
#include "dialog.h"
#include "editor_slide.h"
#include "message_box.h"
#include "messages.h"
#include "rtc.h"
#include "settings_pages.h"
#include "setup_steps.h"
#include "system_frame.h"
#include "text_layouts.h"
#include "ui_controls.h"
#include "ui_flags.h"
#include "user_settings.h"

#define SUB_DISPLAY (*(volatile u32 *)0x04001000)
#define SUB_BLEND ((volatile u32 *)0x04001050)

enum { HOUR, MINUTE };
enum { RIGHT = 16, LEFT = 32, UP = 64, DOWN = 128 };

static const int TimeDigitCells[] = { 1, 2, 3, 4, 5, 6, 7, 9, 8, 10 };
static const short TimeMinuteX[] = { 144, 167 };
static const short TimeHourX[] = { 64, 87 };

static struct {
    int frame;
    struct Time time;
    int waiting;
    struct EditorSlide slide;
    int phase;
    struct TouchButtons buttons;
    int selected;
    int palette[4];
    int showArrows;
    struct MessageBox labels[2];
} TimeMenu;

void SetAlphaBlend(volatile u32 *control, unsigned first, unsigned second, unsigned eva, unsigned evb);
void SaveUserSettings(struct UserSettings *settings);
void ReadCurrentTime(struct Time *time);
void ReadCurrentDate(struct Date *date);
long long SetClockAndComputeOffset(const struct Date *date, const struct Time *time);

static int TimeNextPage(void)
{
    if (GetFrameState()->allowShortcut)
        return PAGE_BIRTHDAY;
    return PAGE_SETTINGS;
}

static int TimePreviousPage(void)
{
    if (GetFrameState()->allowShortcut)
        return PAGE_DATE;
    return PAGE_SETTINGS;
}

static void DrawTime(void)
{
    int hour[2], minute[2], i, palette, y;

    GetSubSpriteList();
    y = TimeMenu.slide.offset >> 12;
    hour[0] = TimeMenu.time.hour / 10;
    hour[1] = TimeMenu.time.hour % 10;
    minute[0] = TimeMenu.time.minute / 10;
    minute[1] = TimeMenu.time.minute % 10;

    palette = TimeMenu.selected == HOUR ? 15 : 2;
    for (i = 0; i < 2; i++)
        DrawCellPaletteMode(GetSubSpriteList(), &MenuCells, &CellLayouts.timeSettings,
                            TimeDigitCells[hour[i]], TimeHourX[i], y, palette, 1);
    DrawCellPaletteMode(GetSubSpriteList(), &MenuCells, &CellLayouts.timeSettings,
                        17, 0, y, palette, 1);

    palette = TimeMenu.selected == MINUTE ? 15 : 2;
    for (i = 0; i < 2; i++)
        DrawCellPaletteMode(GetSubSpriteList(), &MenuCells, &CellLayouts.timeSettings,
                            TimeDigitCells[minute[i]], TimeMinuteX[i], y, palette, 1);
    DrawCellPaletteMode(GetSubSpriteList(), &MenuCells, &CellLayouts.timeSettings,
                        18, 0, y, palette, 1);

    if (TimeMenu.showArrows) {
        DrawCellPaletteMode(GetSubSpriteList(), &MenuCells, &CellLayouts.timeSettings,
                            11, 0, y + TimeMenu.slide.gap, TimeMenu.palette[0], 1);
        DrawCellPaletteMode(GetSubSpriteList(), &MenuCells, &CellLayouts.timeSettings,
                            12, 0, y - TimeMenu.slide.gap, TimeMenu.palette[1], 1);
        DrawCellPaletteMode(GetSubSpriteList(), &MenuCells, &CellLayouts.timeSettings,
                            13, 0, y + TimeMenu.slide.gap, TimeMenu.palette[2], 1);
        DrawCellPaletteMode(GetSubSpriteList(), &MenuCells, &CellLayouts.timeSettings,
                            14, 0, y - TimeMenu.slide.gap, TimeMenu.palette[3], 1);
    }
    DrawBlendedCell(GetSubSpriteList(), &MenuCells, &CellLayouts.timeSettings, 15, 0, y, 1);
    DrawBlendedCell(GetSubSpriteList(), &MenuCells, &CellLayouts.timeSettings, 16, 0, y, 1);
    DrawBlendedCell(GetSubSpriteList(), &MenuCells, &CellLayouts.timeSettings, 0, 0, y, 1);
    DrawMessageSprites(&TimeMenu.labels[HOUR], 0, y, 1, 1);
    DrawMessageSprites(&TimeMenu.labels[MINUTE], 0, y, 1, 1);
}

static int EditTime(struct TouchButtons *buttons)
{
    int page = PAGE_NONE;
    u16 hourKeys = 0, minuteKeys = 0;
    int previous = TimeMenu.selected;

    switch (previous) {
    case HOUR: hourKeys = 0xffff; break;
    case MINUTE: minuteKeys = 0xffff; break;
    }

    if (EditorButtonRepeats(buttons, 2, hourKeys & UP)) {
        if (TimeMenu.time.hour == 23)
            TimeMenu.time.hour = 0;
        else
            TimeMenu.time.hour++;
        TimeMenu.selected = HOUR;
        PlayUiSound(SFX_INCREMENT);
    } else if (EditorButtonRepeats(buttons, 3, hourKeys & DOWN)) {
        if (TimeMenu.time.hour == 0)
            TimeMenu.time.hour = 23;
        else
            TimeMenu.time.hour--;
        TimeMenu.selected = HOUR;
        PlayUiSound(SFX_DECREMENT);
    } else if (EditorButtonRepeats(buttons, 0, minuteKeys & UP)) {
        if (TimeMenu.time.minute == 59)
            TimeMenu.time.minute = 0;
        else
            TimeMenu.time.minute++;
        TimeMenu.selected = MINUTE;
        PlayUiSound(SFX_INCREMENT);
    } else if (EditorButtonRepeats(buttons, 1, minuteKeys & DOWN)) {
        if (TimeMenu.time.minute == 0)
            TimeMenu.time.minute = 59;
        else
            TimeMenu.time.minute--;
        TimeMenu.selected = MINUTE;
        PlayUiSound(SFX_DECREMENT);
    } else if (CheckButtonPress(buttons, 4) || KeysPressed(LEFT)) {
        TimeMenu.selected = HOUR;
    } else if (CheckButtonPress(buttons, 5) || KeysPressed(RIGHT)) {
        TimeMenu.selected = MINUTE;
    }
    if (previous != TimeMenu.selected)
        PlayUiSound(SFX_FOCUS);
    TimeMenu.palette[0] = EditorButtonPalette(buttons, 2, hourKeys & UP);
    TimeMenu.palette[1] = EditorButtonPalette(buttons, 3, hourKeys & DOWN);
    TimeMenu.palette[2] = EditorButtonPalette(buttons, 0, minuteKeys & UP);
    TimeMenu.palette[3] = EditorButtonPalette(buttons, 1, minuteKeys & DOWN);

    if (DialogChoiceSelected(0)) {
        struct Date today;

        /* Preserve today's date, set whole minutes and save the RTC offset.
         * 保留当天日期，按整分钟设置时钟，并保存 RTC 偏移。 */
        ReadCurrentDate(&today);
        TimeMenu.time.second = 0;
        USER_SETTINGS->rtcOffset = SetClockAndComputeOffset(&today, &TimeMenu.time);
        BOOT_SHARED->settingsInvalid = 0;
        SaveUserSettings(USER_SETTINGS);
        if (GetFrameState()->allowShortcut)
            StartStepAnimationBefore(STEP_BIRTHDAY);
        ShowDialog(91, 0);
        TimeMenu.waiting = 1;
        PlayUiSound(SFX_CONFIRM);
        HideFirstChoice();
        HideSecondChoice();
    } else if (DialogChoiceSelected(1)) {
        if (GetFrameState()->allowShortcut)
            StartStepAnimationBefore(STEP_DATE);
        page = TimePreviousPage();
        PlayUiSound(SFX_CANCEL);
    }
    return page;
}

static int AfterTimeSaved(void)
{
    if (DialogActive())
        return PAGE_NONE;
    return TimeNextPage();
}

void InitTimeMenu(void)
{
    volatile u32 clear = 0;
    struct TextContext *context;

    MIi_CpuClearFast(clear, &TimeMenu, sizeof(TimeMenu));
    ReadCurrentTime(&TimeMenu.time);
#if FW_REGION == IQUE || FW_REGION == KOR
    if (!IsValidRtcTime(&TimeMenu.time)) {
        TimeMenu.time.hour = 0;
        TimeMenu.time.minute = 0;
    }
#endif
    TimeMenu.time.second = 0;
    TimeMenu.palette[0] = 2;
    TimeMenu.palette[1] = 2;
    TimeMenu.palette[2] = 2;
    TimeMenu.palette[3] = 2;
    InitEditorSlide(&TimeMenu.slide);
    SUB_DISPLAY = (SUB_DISPLAY & ~0x1f00) | 0x1100;
    SetAlphaBlend(SUB_BLEND, 0, 1, 0, 16);
    ResetTouchButtons(&TimeMenu.buttons);
    SetKeyRepeatMask(UP | DOWN);
    context = ResetSubTextContext();
    InitMessageBox(context, &TimeMenu.labels[HOUR], &TextLayouts.timeSettings, 98);
    InitMessageBox(context, &TimeMenu.labels[MINUTE], &TextLayouts.timeSettings, 99);

    if (GetFrameState()->allowShortcut) {
        ShowFirstChoice();
        ShowSecondChoice();
        SetDialogChoiceText(31, 0);
        SetDialogChoiceText(38, 1);
        SetStepTransitionTarget(STEP_TIME);
    } else {
        SetDialogChoiceText(31, 0);
        SetDialogChoiceText(39, 1);
    }
}

int ShowTimeMenu(void)
{
    int done = 0;

    switch (TimeMenu.phase) {
    case 0:
        if (SlideEditorIn(&TimeMenu.slide, &TimeMenu.frame)) {
            TimeMenu.frame = 0;
            TimeMenu.showArrows = 1;
            TimeMenu.phase = 1;
        }
        break;
    case 1:
        if (CloseEditorGap(&TimeMenu.slide)) {
            EnableChoiceInput();
            done = 1;
        }
        break;
    }
    DrawTime();
    return done;
}

int UpdateTimeMenu(void)
{
    int page = PAGE_NONE;

    UpdateTouchButtons(&TimeMenu.buttons, &ButtonLayouts.timeSettings);
    switch (TimeMenu.waiting) {
    case 0:
        page = EditTime(&TimeMenu.buttons);
        break;
    case 1:
        page = AfterTimeSaved();
        break;
    }
    DrawTime();
    if (page)
        DisableChoiceInput();
    return page;
}

int HideTimeMenu(void)
{
    int done = SlideEditorOut(&TimeMenu.slide, &TimeMenu.frame);
    DrawTime();
    return done;
}
