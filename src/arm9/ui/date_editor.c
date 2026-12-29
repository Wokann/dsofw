#include "nitro/mi.h"
#include "system_language.h"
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

#define SUB_DISPLAY (*(volatile u32 *)0x04001000)
#define SUB_BLEND ((volatile u32 *)0x04001050)

enum { YEAR, MONTH, DAY };
enum { RIGHT = 16, LEFT = 32, UP = 64, DOWN = 128 };

static const int DateDigitCells[] = { 9, 10, 11, 12, 13, 14, 15, 17, 16, 18 };
static const struct {
    short year[2][4];
    short middle[2][2];
    short outer[2][2];
} DateDigitX = {
    { { 17, 40, 63, 86 }, { 145, 168, 191, 214 } },
    { { 128, 151 }, { 80, 103 } },
    { { 192, 215 }, { 16, 39 } }
};
static const short DateFieldX[] = { 15, 127, 191, 143, 15, 79 };
static const short DateLabelX[] = { 63, 151, 215, 191, 39, 103 };

static struct {
    int frame;
    struct Date date;
    int waiting;
    int unknown24;
    struct TouchButtons buttons;
    struct EditorSlide slide;
    int phase;
    int selected;
    int palette[6];
    int fieldX[3], labelX[3];
    const short *digitX[3];
    int order[3];
    int showArrows;
    struct MessageBox labels[3];
} DateMenu;

int GetWeekday(int year, int month, int day);
u16 GetMonthLength(u32 year, u32 month, int forceLeapDay);
void SetAlphaBlend(volatile u32 *control, unsigned first, unsigned second, unsigned eva, unsigned evb);
void SaveUserSettings(struct UserSettings *settings);
void ReadCurrentTime(struct Time *time);
void ReadCurrentDate(struct Date *date);
long long SetClockAndComputeOffset(const struct Date *date, const struct Time *time);

static int DateNextPage(void)
{
    if (GetFrameState()->allowShortcut)
        return PAGE_TIME;
    return PAGE_SETTINGS;
}

static int DatePreviousPage(void)
{
    if (GetFrameState()->allowShortcut)
        return PAGE_THEME;
    return PAGE_SETTINGS;
}

static void DrawDate(void)
{
    int year[4], month[2], day[2], i, palette;
    int y = DateMenu.slide.offset >> 12;

    year[0] = DateMenu.date.year / 1000 % 10;
    year[1] = DateMenu.date.year / 100 % 10;
    year[2] = DateMenu.date.year / 10 % 10;
    year[3] = DateMenu.date.year % 10;
    month[0] = DateMenu.date.month / 10;
    month[1] = DateMenu.date.month % 10;
    day[0] = DateMenu.date.day / 10;
    day[1] = DateMenu.date.day % 10;

    palette = DateMenu.selected == YEAR ? 15 : 2;
    for (i = 0; i < 4; i++)
        DrawCellPaletteMode(GetSubSpriteList(), &MenuCells, &CellLayouts.dateSettings,
                            DateDigitCells[year[i]], DateMenu.digitX[YEAR][i], y, palette, 1);
    DrawCellPaletteMode(GetSubSpriteList(), &MenuCells, &CellLayouts.dateSettings,
                        8, DateMenu.fieldX[YEAR], y, palette, 1);

    palette = DateMenu.selected == MONTH ? 15 : 2;
    for (i = 0; i < 2; i++)
        DrawCellPaletteMode(GetSubSpriteList(), &MenuCells, &CellLayouts.dateSettings,
                            DateDigitCells[month[i]], DateMenu.digitX[MONTH][i], y, palette, 1);
    DrawCellPaletteMode(GetSubSpriteList(), &MenuCells, &CellLayouts.dateSettings,
                        7, DateMenu.fieldX[MONTH], y, palette, 1);

    palette = DateMenu.selected == DAY ? 15 : 2;
    for (i = 0; i < 2; i++)
        DrawCellPaletteMode(GetSubSpriteList(), &MenuCells, &CellLayouts.dateSettings,
                            DateDigitCells[day[i]], DateMenu.digitX[DAY][i], y, palette, 1);
    DrawCellPaletteMode(GetSubSpriteList(), &MenuCells, &CellLayouts.dateSettings,
                        6, DateMenu.fieldX[DAY], y, palette, 1);

    if (DateMenu.showArrows) {
        DrawCellPaletteMode(GetSubSpriteList(), &MenuCells, &CellLayouts.dateSettings,
                            4, DateMenu.fieldX[YEAR], y + DateMenu.slide.gap, DateMenu.palette[0], 1);
        DrawCellPaletteMode(GetSubSpriteList(), &MenuCells, &CellLayouts.dateSettings,
                            5, DateMenu.fieldX[YEAR], y - DateMenu.slide.gap, DateMenu.palette[1], 1);
        DrawCellPaletteMode(GetSubSpriteList(), &MenuCells, &CellLayouts.dateSettings,
                            2, DateMenu.fieldX[MONTH], y + DateMenu.slide.gap, DateMenu.palette[2], 1);
        DrawCellPaletteMode(GetSubSpriteList(), &MenuCells, &CellLayouts.dateSettings,
                            3, DateMenu.fieldX[MONTH], y - DateMenu.slide.gap, DateMenu.palette[3], 1);
        DrawCellPaletteMode(GetSubSpriteList(), &MenuCells, &CellLayouts.dateSettings,
                            1, DateMenu.fieldX[DAY], y + DateMenu.slide.gap, DateMenu.palette[4], 1);
        DrawCellPaletteMode(GetSubSpriteList(), &MenuCells, &CellLayouts.dateSettings,
                            0, DateMenu.fieldX[DAY], y - DateMenu.slide.gap, DateMenu.palette[5], 1);
    }
    DrawMessageSprites(&DateMenu.labels[YEAR], DateMenu.labelX[YEAR], y, 1, 1);
    DrawMessageSprites(&DateMenu.labels[MONTH], DateMenu.labelX[MONTH], y, 1, 1);
    DrawMessageSprites(&DateMenu.labels[DAY], DateMenu.labelX[DAY], y, 1, 1);
}

static int EditDate(struct TouchButtons *buttons)
{
    int page = PAGE_NONE;
    u16 yearKeys = 0, monthKeys = 0, dayKeys = 0;
    int days = GetMonthLength(DateMenu.date.year, DateMenu.date.month, 0);
    int previous = DateMenu.selected;

    switch (previous) {
    case YEAR: yearKeys = 0xffff; break;
    case MONTH: monthKeys = 0xffff; break;
    case DAY: dayKeys = 0xffff; break;
    }

    if (EditorButtonRepeats(buttons, 4, yearKeys & UP)) {
        if (DateMenu.date.year == 2099)
            DateMenu.date.year = 2000;
        else
            DateMenu.date.year++;
        DateMenu.selected = YEAR;
        PlayUiSound(SFX_INCREMENT);
    } else if (EditorButtonRepeats(buttons, 5, yearKeys & DOWN)) {
        if (DateMenu.date.year == 2000)
            DateMenu.date.year = 2099;
        else
            DateMenu.date.year--;
        DateMenu.selected = YEAR;
        PlayUiSound(SFX_DECREMENT);
    } else if (EditorButtonRepeats(buttons, 2, monthKeys & UP)) {
        if (DateMenu.date.month == 12)
            DateMenu.date.month = 1;
        else
            DateMenu.date.month++;
        DateMenu.selected = MONTH;
        PlayUiSound(SFX_INCREMENT);
    } else if (EditorButtonRepeats(buttons, 3, monthKeys & DOWN)) {
        if (DateMenu.date.month == 1)
            DateMenu.date.month = 12;
        else
            DateMenu.date.month--;
        DateMenu.selected = MONTH;
        PlayUiSound(SFX_DECREMENT);
    } else if (EditorButtonRepeats(buttons, 1, dayKeys & UP)) {
        if (DateMenu.date.day == days)
            DateMenu.date.day = 1;
        else
            DateMenu.date.day++;
        DateMenu.selected = DAY;
        PlayUiSound(SFX_INCREMENT);
    } else if (EditorButtonRepeats(buttons, 0, dayKeys & DOWN)) {
        if (DateMenu.date.day == 1)
            DateMenu.date.day = days;
        else
            DateMenu.date.day--;
        DateMenu.selected = DAY;
        PlayUiSound(SFX_DECREMENT);
    } else if (CheckButtonPress(buttons, 8)) {
        DateMenu.selected = YEAR;
    } else if (CheckButtonPress(buttons, 7)) {
        DateMenu.selected = MONTH;
    } else if (CheckButtonPress(buttons, 6)) {
        DateMenu.selected = DAY;
    } else if (KeysPressed(LEFT)) {
        int current = DateMenu.selected;

        if (current == DateMenu.order[1])
            DateMenu.selected = DateMenu.order[0];
        else if (current == DateMenu.order[2])
            DateMenu.selected = DateMenu.order[1];
    } else if (KeysPressed(RIGHT)) {
        if (DateMenu.selected == DateMenu.order[0])
            DateMenu.selected = DateMenu.order[1];
        else if (DateMenu.selected == DateMenu.order[1])
            DateMenu.selected = DateMenu.order[2];
    }

    days = GetMonthLength(DateMenu.date.year, DateMenu.date.month, 0);
    if (DateMenu.date.day > days)
        DateMenu.date.day = (u8)days;
    if (previous != DateMenu.selected)
        PlayUiSound(SFX_FOCUS);
    DateMenu.palette[0] = EditorButtonPalette(buttons, 4, yearKeys & UP);
    DateMenu.palette[1] = EditorButtonPalette(buttons, 5, yearKeys & DOWN);
    DateMenu.palette[2] = EditorButtonPalette(buttons, 2, monthKeys & UP);
    DateMenu.palette[3] = EditorButtonPalette(buttons, 3, monthKeys & DOWN);
    DateMenu.palette[4] = EditorButtonPalette(buttons, 1, dayKeys & UP);
    DateMenu.palette[5] = EditorButtonPalette(buttons, 0, dayKeys & DOWN);

    if (DialogChoiceSelected(0)) {
        struct Time time;

        ReadCurrentTime(&time);
    #if FW_REGION == IQUE || FW_REGION == KOR
        if (!IsValidRtcTime(&time)) {
            time.hour = 0;
            time.minute = 0;
        }
    #endif
        time.second = 0;
        /* The RTC counts from 2000. Keep the four-digit year for the saved dialog.
         * RTC 年份从 2000 起算，确认框显示期间仍需绘制四位年份。 */
    #if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
        DateMenu.date.weekday = GetWeekday(DateMenu.date.year, DateMenu.date.month, DateMenu.date.day);
    #endif
        DateMenu.date.year -= 2000;
        USER_SETTINGS->rtcOffset = SetClockAndComputeOffset(&DateMenu.date, &time);
        BOOT_SHARED->settingsInvalid = 0;
        SaveUserSettings(USER_SETTINGS);
        if (GetFrameState()->allowShortcut)
            StartStepAnimationBefore(STEP_TIME);
        ShowDialog(81, 0);
        DateMenu.date.year += 2000;
        DateMenu.unknown24 = 0;
        DateMenu.waiting = 1;
        PlayUiSound(SFX_CONFIRM);
        HideFirstChoice();
        HideSecondChoice();
    } else if (DialogChoiceSelected(1)) {
        if (GetFrameState()->allowShortcut)
            StartStepAnimationBefore(STEP_THEME);
        DateMenu.unknown24 = 0;
        page = DatePreviousPage();
        PlayUiSound(SFX_CANCEL);
    }
    return page;
}

static int AfterDateSaved(void)
{
    if (DialogActive())
        return PAGE_NONE;
    return DateNextPage();
}

void InitDateMenu(void)
{
    struct Date date;
    struct TextContext *context;
    int i;
    volatile u32 clear;

    ReadCurrentDate(&date);

#if FW_REGION == IQUE || FW_REGION == KOR
    if (!IsValidRtcDate(&date)) {
        date.year = 0;
        date.month = 1;
        date.day = 1;
    }
#endif

    clear = 0;
    MIi_CpuClearFast(clear, &DateMenu, sizeof(DateMenu));
    DateMenu.date = date;
    DateMenu.date.year += 2000;

    if (SYSTEM_LANGUAGE == JAPANESE
    #if FW_REGION == IQUE || FW_REGION == KOR
        || SYSTEM_LANGUAGE == REGION_LANGUAGE
        #ifdef EXTEND_8_LANGUAGES
        || SYSTEM_LANGUAGE == CHINESE
        #endif
    #endif
    ) {
        DateMenu.fieldX[YEAR] = DateFieldX[0];
        DateMenu.fieldX[MONTH] = DateFieldX[1];
        DateMenu.fieldX[DAY] = DateFieldX[2];
        DateMenu.digitX[YEAR] = DateDigitX.year[0];
        DateMenu.digitX[MONTH] = DateDigitX.middle[0];
        DateMenu.digitX[DAY] = DateDigitX.outer[0];
        DateMenu.labelX[YEAR] = DateLabelX[0];
        DateMenu.labelX[MONTH] = DateLabelX[1];
        DateMenu.labelX[DAY] = DateLabelX[2];
        DateMenu.order[0] = YEAR;
        DateMenu.order[1] = MONTH;
        DateMenu.order[2] = DAY;
    } else if (SYSTEM_LANGUAGE == ENGLISH) {
        DateMenu.fieldX[YEAR] = DateFieldX[3];
        DateMenu.fieldX[MONTH] = DateFieldX[4];
        DateMenu.fieldX[DAY] = DateFieldX[5];
        DateMenu.digitX[YEAR] = DateDigitX.year[1];
        DateMenu.digitX[MONTH] = DateDigitX.outer[1];
        DateMenu.digitX[DAY] = DateDigitX.middle[1];
        DateMenu.labelX[YEAR] = DateLabelX[3];
        DateMenu.labelX[MONTH] = DateLabelX[4];
        DateMenu.labelX[DAY] = DateLabelX[5];
        DateMenu.order[0] = MONTH;
        DateMenu.order[1] = DAY;
        DateMenu.order[2] = YEAR;
    } else {
        DateMenu.fieldX[YEAR] = DateFieldX[3];
        DateMenu.fieldX[MONTH] = DateFieldX[5];
        DateMenu.fieldX[DAY] = DateFieldX[4];
        DateMenu.digitX[YEAR] = DateDigitX.year[1];
        DateMenu.digitX[MONTH] = DateDigitX.middle[1];
        DateMenu.digitX[DAY] = DateDigitX.outer[1];
        DateMenu.labelX[YEAR] = DateLabelX[3];
        DateMenu.labelX[MONTH] = DateLabelX[5];
        DateMenu.labelX[DAY] = DateLabelX[4];
        DateMenu.order[0] = DAY;
        DateMenu.order[1] = MONTH;
        DateMenu.order[2] = YEAR;
    }
    DateMenu.selected = DateMenu.order[0];
    for (i = 0; i < 6; i++)
        DateMenu.palette[i] = 2;
    InitEditorSlide(&DateMenu.slide);
    SUB_DISPLAY = (SUB_DISPLAY & ~0x1f00) | 0x1100;
    SetAlphaBlend(SUB_BLEND, 0, 1, 0, 16);
    ResetTouchButtons(&DateMenu.buttons);
    SetKeyRepeatMask(UP | DOWN);
    context = ResetSubTextContext();
    InitMessageBox(context, &DateMenu.labels[YEAR], &TextLayouts.dateSettings, 30);
    InitMessageBox(context, &DateMenu.labels[MONTH], &TextLayouts.dateSettings, 29);
    InitMessageBox(context, &DateMenu.labels[DAY], &TextLayouts.dateSettings, 28);

    GetButtonBounds(&ButtonLayouts.dateSettings, 4)->x.position = DateMenu.fieldX[YEAR];
    GetButtonBounds(&ButtonLayouts.dateSettings, 5)->x.position = DateMenu.fieldX[YEAR];
    GetButtonBounds(&ButtonLayouts.dateSettings, 8)->x.position = DateMenu.fieldX[YEAR];
    GetButtonBounds(&ButtonLayouts.dateSettings, 2)->x.position = DateMenu.fieldX[MONTH];
    GetButtonBounds(&ButtonLayouts.dateSettings, 3)->x.position = DateMenu.fieldX[MONTH];
    GetButtonBounds(&ButtonLayouts.dateSettings, 7)->x.position = DateMenu.fieldX[MONTH];
    GetButtonBounds(&ButtonLayouts.dateSettings, 1)->x.position = DateMenu.fieldX[DAY];
    GetButtonBounds(&ButtonLayouts.dateSettings, 0)->x.position = DateMenu.fieldX[DAY];
    GetButtonBounds(&ButtonLayouts.dateSettings, 6)->x.position = DateMenu.fieldX[DAY];

    if (GetFrameState()->allowShortcut) {
        SetStepTransitionTarget(STEP_DATE);
        ShowFirstChoice();
        ShowSecondChoice();
        SetDialogChoiceText(31, 0);
        SetDialogChoiceText(38, 1);
    } else {
        SetDialogChoiceText(31, 0);
        SetDialogChoiceText(39, 1);
    }
}

int ShowDateMenu(void)
{
    int done = 0;

    switch (DateMenu.phase) {
    case 0:
        if (SlideEditorIn(&DateMenu.slide, &DateMenu.frame)) {
            DateMenu.frame = 0;
            DateMenu.showArrows = 1;
            DateMenu.phase = 1;
        }
        break;
    case 1:
        if (CloseEditorGap(&DateMenu.slide)) {
            EnableChoiceInput();
            done = 1;
        }
        break;
    }
    DrawDate();
    return done;
}

int UpdateDateMenu(void)
{
    int page = PAGE_NONE;

    UpdateTouchButtons(&DateMenu.buttons, &ButtonLayouts.dateSettings);
    switch (DateMenu.waiting) {
    case 0:
        page = EditDate(&DateMenu.buttons);
        break;
    case 1:
        page = AfterDateSaved();
        break;
    }
    DrawDate();
    if (page)
        DisableChoiceInput();
    return page;
}

int HideDateMenu(void)
{
    int done = SlideEditorOut(&DateMenu.slide, &DateMenu.frame);
    DrawDate();
    return done;
}
