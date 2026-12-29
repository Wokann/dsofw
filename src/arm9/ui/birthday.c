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
#include "settings_pages.h"
#include "setup_steps.h"
#include "system_frame.h"
#include "text_layouts.h"
#include "ui_controls.h"
#include "ui_flags.h"

#define SUB_DISPLAY (*(volatile u32 *)0x04001000)
#define SUB_BLEND ((volatile u32 *)0x04001050)
#define MAIN_BRIGHTNESS ((volatile u16 *)0x0400006c)
#define SUB_BRIGHTNESS ((volatile u16 *)0x0400106c)

enum { MONTH, DAY };
enum { EDIT_BIRTHDAY, SAVED, CONFIRM_SETUP, POWER_DOWN };
enum { RIGHT = 16, LEFT = 32, UP = 64, DOWN = 128 };

static const int BirthdayDigitCells[] = { 6, 7, 8, 9, 10, 11, 12, 13, 14, 15 };
static const short BirthdayDigitX[2][2] = { { 64, 87 }, { 144, 167 } };
static const short BirthdayFieldX[] = { 63, 143 };
static const short BirthdayLabelX[] = { 88, 168 };
static const short BirthdayFieldKey[] = { LEFT, RIGHT };

static struct {
    int frame;
    struct Birthday date;
    int state, selected;
    struct TouchButtons buttons;
    struct EditorSlide slide;
    int phase;
    int palette[4];
    int fieldX[2], labelX[2];
    const short *digitX[2];
    int key[2];
    int showArrows;
    struct MessageBox labels[2];
} BirthdayMenu;

void SetAlphaBlend(volatile u32 *control, unsigned first, unsigned second, unsigned eva, unsigned evb);
void SaveUserSettings(struct UserSettings *settings);
void SetMasterBrightness(volatile u16 *reg, int brightness);
int RequestPowerOff(void);
u16 GetMonthLength(u32 year, u32 month, int forceLeapDay);

static int BirthdayPreviousPage(void)
{
    if (GetFrameState()->allowShortcut)
        return PAGE_TIME;
    return PAGE_SETTINGS;
}

static void DrawBirthday(void)
{
    int month[2], day[2], i, palette, y;

    GetSubSpriteList();
    y = BirthdayMenu.slide.offset >> 12;
    month[0] = BirthdayMenu.date.month / 10;
    month[1] = BirthdayMenu.date.month % 10;
    day[0] = BirthdayMenu.date.day / 10;
    day[1] = BirthdayMenu.date.day % 10;

    palette = BirthdayMenu.selected == MONTH ? 15 : 2;
    for (i = 0; i < 2; i++)
        DrawCellPaletteMode(GetSubSpriteList(), &MenuCells, &CellLayouts.birthday,
                            BirthdayDigitCells[month[i]], BirthdayMenu.digitX[MONTH][i], y, palette, 1);
    DrawCellPaletteMode(GetSubSpriteList(), &MenuCells, &CellLayouts.birthday,
                        4, BirthdayMenu.fieldX[MONTH], y, palette, 1);

    palette = BirthdayMenu.selected == DAY ? 15 : 2;
    for (i = 0; i < 2; i++)
        DrawCellPaletteMode(GetSubSpriteList(), &MenuCells, &CellLayouts.birthday,
                            BirthdayDigitCells[day[i]], BirthdayMenu.digitX[DAY][i], y, palette, 1);
    DrawCellPaletteMode(GetSubSpriteList(), &MenuCells, &CellLayouts.birthday,
                        5, BirthdayMenu.fieldX[DAY], y, palette, 1);

    if (BirthdayMenu.showArrows) {
        DrawCellPaletteMode(GetSubSpriteList(), &MenuCells, &CellLayouts.birthday,
                            3, BirthdayMenu.fieldX[MONTH], y + BirthdayMenu.slide.gap, BirthdayMenu.palette[0], 1);
        DrawCellPaletteMode(GetSubSpriteList(), &MenuCells, &CellLayouts.birthday,
                            2, BirthdayMenu.fieldX[MONTH], y - BirthdayMenu.slide.gap, BirthdayMenu.palette[1], 1);
        DrawCellPaletteMode(GetSubSpriteList(), &MenuCells, &CellLayouts.birthday,
                            1, BirthdayMenu.fieldX[DAY], y + BirthdayMenu.slide.gap, BirthdayMenu.palette[2], 1);
        DrawCellPaletteMode(GetSubSpriteList(), &MenuCells, &CellLayouts.birthday,
                            0, BirthdayMenu.fieldX[DAY], y - BirthdayMenu.slide.gap, BirthdayMenu.palette[3], 1);
    }
    DrawMessageSprites(&BirthdayMenu.labels[MONTH], BirthdayMenu.labelX[MONTH], y, 1, 1);
    DrawMessageSprites(&BirthdayMenu.labels[DAY], BirthdayMenu.labelX[DAY], y, 1, 1);
}

static int EditBirthday(struct TouchButtons *buttons)
{
    int page = PAGE_NONE;
    int days = GetMonthLength(0, BirthdayMenu.date.month, 1);
    u16 monthKeys = 0, dayKeys = 0;
    int previous = BirthdayMenu.selected;

    switch (previous) {
    case MONTH: monthKeys = 0xffff; break;
    case DAY: dayKeys = 0xffff; break;
    }

    if (EditorButtonRepeats(buttons, 3, monthKeys & UP)) {
        if (++BirthdayMenu.date.month > 12)
            BirthdayMenu.date.month = 1;
        BirthdayMenu.selected = MONTH;
        PlayUiSound(SFX_INCREMENT);
    } else if (EditorButtonRepeats(buttons, 2, monthKeys & DOWN)) {
        if (--BirthdayMenu.date.month < 1)
            BirthdayMenu.date.month = 12;
        BirthdayMenu.selected = MONTH;
        PlayUiSound(SFX_DECREMENT);
    } else if (EditorButtonRepeats(buttons, 1, dayKeys & UP)) {
        if (++BirthdayMenu.date.day > days)
            BirthdayMenu.date.day = 1;
        BirthdayMenu.selected = DAY;
        PlayUiSound(SFX_INCREMENT);
    } else if (EditorButtonRepeats(buttons, 0, dayKeys & DOWN)) {
        if (--BirthdayMenu.date.day < 1)
            BirthdayMenu.date.day = days;
        BirthdayMenu.selected = DAY;
        PlayUiSound(SFX_DECREMENT);
    } else if (CheckButtonPress(buttons, 4) || KeysPressed(BirthdayMenu.key[MONTH])) {
        BirthdayMenu.selected = MONTH;
    } else if (CheckButtonPress(buttons, 5) || KeysPressed(BirthdayMenu.key[DAY])) {
        BirthdayMenu.selected = DAY;
    }

    /* A birthday has no year. Keep February 29 valid and clamp shorter months.
     * 生日不含年份，允许 2 月 29 日，切换月份后将日期限制在当月内。 */
    days = GetMonthLength(0, BirthdayMenu.date.month, 1);
    if (BirthdayMenu.date.day > days)
        BirthdayMenu.date.day = days;
    if (previous != BirthdayMenu.selected)
        PlayUiSound(SFX_FOCUS);
    BirthdayMenu.palette[0] = EditorButtonPalette(buttons, 3, monthKeys & UP);
    BirthdayMenu.palette[1] = EditorButtonPalette(buttons, 2, monthKeys & DOWN);
    BirthdayMenu.palette[2] = EditorButtonPalette(buttons, 1, dayKeys & UP);
    BirthdayMenu.palette[3] = EditorButtonPalette(buttons, 0, dayKeys & DOWN);

    if (DialogChoiceSelected(0)) {
        BOOT_SHARED->settingsInvalid = 0;
        USER_SETTINGS->profile.birthday.month = BirthdayMenu.date.month;
        USER_SETTINGS->profile.birthday.day = BirthdayMenu.date.day;
        SaveUserSettings(USER_SETTINGS);
        ShowDialog(77, 0);
        BirthdayMenu.state = SAVED;
        PlayUiSound(SFX_CONFIRM);
        if (GetFrameState()->allowShortcut)
            StartStepAnimationBefore(STEP_DONE);
        HideFirstChoice();
        HideSecondChoice();
    } else if (DialogChoiceSelected(1)) {
        PlayUiSound(SFX_CANCEL);
        page = BirthdayPreviousPage();
    }
    return page;
}

static int AfterBirthdaySaved(void)
{
    if (!DialogActive()) {
        if (GetFrameState()->allowShortcut) {
            ShowFirstChoice();
            ShowSecondChoice();
            SetDialogChoiceText(37, 0);
            SetDialogChoiceText(39, 1);
            ShowDialog(73, 1);
            BirthdayMenu.state = CONFIRM_SETUP;
            SetStepTransitionTarget(STEP_DONE);
        } else {
            return PAGE_SETTINGS;
        }
    }
    return PAGE_NONE;
}

static void ConfirmSetup(struct TouchButtons *buttons)
{
    if (!DialogActive()) {
        BirthdayMenu.state = EDIT_BIRTHDAY;
    } else if (!DialogClosing()) {
        if (DialogChoiceSelected(0)) {
            BirthdayMenu.frame = 0;
            BirthdayMenu.state = POWER_DOWN;
            if (GetFrameState()->option9) {
                USER_SETTINGS->option9 = 0;
                USER_SETTINGS->option12 = 1;
            }
            BOOT_SHARED->settingsInvalid = 0;
            /* ReadBootOptions checks these five bits together at the next boot.
             * 下次开机时，ReadBootOptions 会一起检查这五位。 */
            USER_SETTINGS->option13 = 1;
            USER_SETTINGS->option11 = 1;
            USER_SETTINGS->option15 = 1;
            USER_SETTINGS->option14 = 1;
            USER_SETTINGS->option10 = 1;
            SaveUserSettings(USER_SETTINGS);
            PlayUiSound(SFX_ACCEPT);
        } else if (DialogChoiceSelected(1)) {
            SetDialogChoiceText(31, 0);
            SetDialogChoiceText(38, 1);
            SetStepTransitionTarget(STEP_BIRTHDAY);
            CloseDialog();
            PlayUiSound(SFX_CANCEL);
        }
    }
}

static void FadeBeforePowerOff(void)
{
    if (++BirthdayMenu.frame <= 30) {
        int brightness = -16 * BirthdayMenu.frame / 30;
        SetMasterBrightness(MAIN_BRIGHTNESS, brightness);
        SetMasterBrightness(SUB_BRIGHTNESS, brightness);
    } else {
        RequestPowerOff();
    }
}

void InitBirthdayMenu(void)
{
    volatile u32 clear = 0;
    const struct Birthday *birthday = &USER_SETTINGS->profile.birthday;
    int days;
    struct TextContext *context;

    MIi_CpuClearFast(clear, &BirthdayMenu, sizeof(BirthdayMenu));
    BirthdayMenu.date.month = birthday->month;
    BirthdayMenu.date.day = birthday->day;
    if (BirthdayMenu.date.month < 1 || BirthdayMenu.date.month > 12)
        BirthdayMenu.date.month = 1;
    days = GetMonthLength(0, BirthdayMenu.date.month, 1);
    if (BirthdayMenu.date.day < 1 || days < BirthdayMenu.date.day)
        BirthdayMenu.date.day = 1;

    /* The left field is the month in Japanese and English, the day otherwise.
     * 日语、英语的左栏是月，其他语言的左栏是日。 */
    switch (SYSTEM_LANGUAGE) {
    case JAPANESE:
    case ENGLISH:
#if FW_REGION == IQUE || FW_REGION == KOR
    #ifdef EXTEND_8_LANGUAGES
    case CHINESE:
    #endif
    case REGION_LANGUAGE:
#endif
        BirthdayMenu.fieldX[MONTH] = BirthdayFieldX[0];
        BirthdayMenu.fieldX[DAY] = BirthdayFieldX[1];
        BirthdayMenu.digitX[MONTH] = BirthdayDigitX[0];
        BirthdayMenu.digitX[DAY] = BirthdayDigitX[1];
        BirthdayMenu.labelX[MONTH] = BirthdayLabelX[0];
        BirthdayMenu.labelX[DAY] = BirthdayLabelX[1];
        BirthdayMenu.key[MONTH] = BirthdayFieldKey[0];
        BirthdayMenu.key[DAY] = BirthdayFieldKey[1];
        BirthdayMenu.selected = MONTH;
        break;
    default:
        BirthdayMenu.fieldX[MONTH] = BirthdayFieldX[1];
        BirthdayMenu.fieldX[DAY] = BirthdayFieldX[0];
        BirthdayMenu.digitX[MONTH] = BirthdayDigitX[1];
        BirthdayMenu.digitX[DAY] = BirthdayDigitX[0];
        BirthdayMenu.labelX[MONTH] = BirthdayLabelX[1];
        BirthdayMenu.labelX[DAY] = BirthdayLabelX[0];
        BirthdayMenu.key[MONTH] = BirthdayFieldKey[1];
        BirthdayMenu.key[DAY] = BirthdayFieldKey[0];
        BirthdayMenu.selected = DAY;
        break;
    }

    BirthdayMenu.palette[0] = 2;
    BirthdayMenu.palette[1] = 2;
    BirthdayMenu.palette[2] = 2;
    BirthdayMenu.palette[3] = 2;
    InitEditorSlide(&BirthdayMenu.slide);
    SUB_DISPLAY = (SUB_DISPLAY & ~0x1f00) | 0x1100;
    SetAlphaBlend(SUB_BLEND, 0, 1, 0, 16);
    ResetTouchButtons(&BirthdayMenu.buttons);
    SetKeyRepeatMask(UP | DOWN);
    context = ResetSubTextContext();
    InitMessageBox(context, &BirthdayMenu.labels[MONTH], &TextLayouts.birthday, 23);
    InitMessageBox(context, &BirthdayMenu.labels[DAY], &TextLayouts.birthday, 22);

    GetButtonBounds(&ButtonLayouts.birthday, 3)->x.position = BirthdayMenu.fieldX[MONTH];
    GetButtonBounds(&ButtonLayouts.birthday, 2)->x.position = BirthdayMenu.fieldX[MONTH];
    GetButtonBounds(&ButtonLayouts.birthday, 4)->x.position = BirthdayMenu.fieldX[MONTH];
    GetButtonBounds(&ButtonLayouts.birthday, 1)->x.position = BirthdayMenu.fieldX[DAY];
    GetButtonBounds(&ButtonLayouts.birthday, 0)->x.position = BirthdayMenu.fieldX[DAY];
    GetButtonBounds(&ButtonLayouts.birthday, 5)->x.position = BirthdayMenu.fieldX[DAY];
    if (GetFrameState()->allowShortcut) {
        ShowFirstChoice();
        ShowSecondChoice();
        SetDialogChoiceText(31, 0);
        SetDialogChoiceText(38, 1);
        SetStepTransitionTarget(STEP_BIRTHDAY);
    } else {
        SetDialogChoiceText(31, 0);
        SetDialogChoiceText(39, 1);
    }
}

int ShowBirthdayMenu(void)
{
    int done = 0;

    switch (BirthdayMenu.phase) {
    case 0:
        if (SlideEditorIn(&BirthdayMenu.slide, &BirthdayMenu.frame)) {
            BirthdayMenu.frame = 0;
            BirthdayMenu.showArrows = 1;
            BirthdayMenu.phase = 1;
        }
        break;
    case 1:
        if (CloseEditorGap(&BirthdayMenu.slide)) {
            EnableChoiceInput();
            done = 1;
        }
        break;
    }
    DrawBirthday();
    return done;
}

int UpdateBirthdayMenu(void)
{
    int page = PAGE_NONE;

    UpdateTouchButtons(&BirthdayMenu.buttons, &ButtonLayouts.birthday);
    switch (BirthdayMenu.state) {
    case EDIT_BIRTHDAY:
        page = EditBirthday(&BirthdayMenu.buttons);
        break;
    case SAVED:
        page = AfterBirthdaySaved();
        break;
    case CONFIRM_SETUP:
        ConfirmSetup(&BirthdayMenu.buttons);
        break;
    case POWER_DOWN:
        FadeBeforePowerOff();
        break;
    }
    DrawBirthday();
    if (page)
        DisableChoiceInput();
    return page;
}

int HideBirthdayMenu(void)
{
    int done = SlideEditorOut(&BirthdayMenu.slide, &BirthdayMenu.frame);
    DrawBirthday();
    return done;
}
