#include "graphics_resources.h"
#include "ui_sound.h"
#include "button_layouts.h"
#include "cell_layouts.h"
#include "dialog.h"
#include "graphics_load.h"
#include "settings_navigation.h"
#include "settings_pages.h"
#include "system_frame.h"
#include "ui_controls.h"
#include "ui_flags.h"
#include "user_settings.h"

#define SUB_DISPLAY (*(volatile u32 *)0x04001000)
#define SUB_BG1 (*(volatile u16 *)0x0400100a)
#define SUB_SCROLL0 (*(volatile u32 *)0x04001010)
#define SUB_SCROLL1 (*(volatile u32 *)0x04001014)
#define SUB_BLEND ((volatile u32 *)0x04001050)
#define SUB_ALPHA (*(volatile u16 *)0x04001052)
#define MAIN_BRIGHTNESS ((volatile u16 *)0x0400006c)
#define SUB_BRIGHTNESS ((volatile u16 *)0x0400106c)
#define CELLS &MenuCells, &CellLayouts.settingsMenu

/* Four groups, then their children. Each direction stores an icon index or -1.
 * 前四项是分组，其余是子项。方向值是图标索引，-1 表示不能移动。 */
static const struct IconInfo SettingsIconInfo[] = {
    { 13,  0, {  0, 32 }, {   0,   0 }, OPTIONS, -1, -1, -1,  1 },
    {  6,  1, {  0, 32 }, {  48,   0 }, CLOCK,   -1, -1,  0,  2 },
    {  7,  2, {  0, 32 }, {  96,   0 }, PROFILE, -1, -1,  1,  3 },
    {  4,  3, {  0, 32 }, { 144,   0 }, TOUCH,   -1, -1,  2, -1 },

    /* Language, GBA screen, boot mode. / 语言、GBA 屏幕、启动方式。 */
    {  8,  4, {  0,  0 }, {   0, -48 }, OPTIONS,  6, -1, -1,  5 },
    {  9,  5, {  0,  0 }, {  48, -48 }, OPTIONS,  6, -1,  4, -1 },
    {  5,  8, {  0,  0 }, {   0, -96 }, OPTIONS, -1,  4, -1,  5 },

    /* Alarm, date, time. / 闹钟、日期、时间。 */
    { 11,  5, { 48,  0 }, {  48, -48 }, CLOCK,    8, -1, -1,  9 },
    { 10,  9, { 48,  0 }, {  48, -96 }, CLOCK,   -1,  7, -1,  9 },
    { 12,  6, { 48,  0 }, {  96, -48 }, CLOCK,    8, -1,  7, -1 },

    /* Name, birthday, message, theme. / 昵称、生日、留言、主题。 */
    {  2,  6, { 96,  0 }, {  96, -48 }, PROFILE, 13, -1, 11, 12 },
    {  0,  5, { 96,  0 }, {  48, -48 }, PROFILE, 13, -1, -1, 10 },
    {  3,  7, { 96,  0 }, { 144, -48 }, PROFILE, 13, -1, 10, -1 },
    {  1, 10, { 96,  0 }, {  96, -96 }, PROFILE, -1, 10, 11, 12 }
};

const struct IconPalette SettingsPalettes[] = {
    { 12, 13, 14, 4 }, { 9, 10, 11, 4 }, { 6, 7, 8, 4 }, { 0, 1, 1, 4 }
};
const int RootIcon[] = { 0, 1, 2, 3 };
const int FirstIcon[] = { 4, 7, 10, 3 };
static struct SettingsMenu SettingsMenuState;

void SetMasterBrightness(volatile u16 *reg, int brightness);
int RequestPowerOff(void);
void SetPanelMode(int mode);
void SetAlphaBlend(volatile u32 *control, unsigned first, unsigned second, unsigned eva, unsigned evb);

static int CollapseIcons(struct Icon *icons, int count, struct Icon *anchor)
{
    int i, done = 1;

    /* Gather at the first child, then return to the parent.
     * 先收拢到首个子项，再一起退回主图标。 */
    for (i = 0; i < count; i++) {
        struct Icon *icon = &icons[i];
        if (icon->pos.x < anchor->pos.x) {
            SHIFT_ICON(icon->pos.x, +);
            done = 0;
        } else if (icon->pos.x > anchor->pos.x) {
            SHIFT_ICON(icon->pos.x, -);
            done = 0;
        } else if (icon->pos.y < anchor->pos.y) {
            SHIFT_ICON(icon->pos.y, +);
            done = 0;
        }
    }
    if (done) {
        for (i = 0; i < count; i++) {
            struct Icon *icon = &icons[i];
            const struct IconInfo *info = icon->info;
            if (icon->pos.x < info->start.x) {
                SHIFT_ICON(icon->pos.x, +);
                done = 0;
            } else if (icon->pos.x > info->start.x) {
                SHIFT_ICON(icon->pos.x, -);
                done = 0;
            } else if (icon->pos.y < info->start.y) {
                SHIFT_ICON(icon->pos.y, +);
                done = 0;
            }
        }
    }
    return done;
}

static int SelectGroup(struct SettingsMenu *menu)
{
    int page = PAGE_NONE;
    struct TouchButtons *buttons = &menu->buttons;
    int i;

    if (menu->pending == OPEN_OPTIONS || CheckButtonRelease(buttons, menu->icons[OPTIONS].info->button) ||
        ConfirmOn(menu, OPTIONS) || UpOn(menu, OPTIONS)) {
        PlayUiSound(SFX_SETTINGS_OPEN);
        SetPanelMode(3);
        SetDialogChoiceText(38, 1);
        for (i = 0; i < 3; i++)
            (menu->icons + 4)[i].visible = 1;
        menu->selected = &menu->icons[FirstIcon[OPTIONS]];
        menu->state = OPEN_OPTIONS;
    } else if (menu->pending == OPEN_CLOCK || CheckButtonRelease(buttons, menu->icons[CLOCK].info->button) ||
        ConfirmOn(menu, CLOCK) || UpOn(menu, CLOCK)) {
        PlayUiSound(SFX_SETTINGS_OPEN);
        SetPanelMode(2);
        SetDialogChoiceText(38, 1);
        for (i = 0; i < 3; i++)
            (menu->icons + 7)[i].visible = 1;
        menu->selected = &menu->icons[FirstIcon[CLOCK]];
        menu->state = OPEN_CLOCK;
    } else if (menu->pending == OPEN_PROFILE || CheckButtonRelease(buttons, menu->icons[PROFILE].info->button) ||
        ConfirmOn(menu, PROFILE) || UpOn(menu, PROFILE)) {
        PlayUiSound(SFX_SETTINGS_OPEN);
        SetPanelMode(1);
        SetDialogChoiceText(38, 1);
        for (i = 0; i < 4; i++)
            (menu->icons + 10)[i].visible = 1;
        menu->selected = &menu->icons[FirstIcon[PROFILE]];
        menu->state = OPEN_PROFILE;
    } else if (menu->pending == CALIBRATING || CheckButtonRelease(buttons, menu->icons[TOUCH].info->button) ||
        ConfirmOn(menu, TOUCH)) {
        menu->state = CALIBRATING;
        SetPanelMode(4);
        menu->selected = &menu->icons[FirstIcon[TOUCH]];
        page = PAGE_CALIBRATION;
    } else if (DialogChoiceSelected(1)) {
        PlayUiSound(SFX_SELECT);
        SetDialogChoiceText(37, 0);
        SetDialogChoiceText(39, 1);
        ShowDialog(72, 1);
        menu->state = CONFIRM_QUIT;
    } else {
        MoveSelection(menu);
    }
    menu->pending = -1;
    return page;
}

static void OpenOptions(struct SettingsMenu *menu)
{
    if (ExpandIcons(&menu->icons[4], 3))
        menu->state = IN_OPTIONS;
}

static int SelectOption(struct SettingsMenu *menu)
{
    int page = PAGE_NONE;
    struct TouchButtons *buttons = &menu->buttons;

    if (CheckButtonRelease(buttons, menu->icons[OPTIONS].info->button) || DialogChoiceSelected(1) ||
        DownOn(menu, 4) || DownOn(menu, 5)) {
        PlayUiSound(SFX_SETTINGS_CLOSE);
        SetPanelMode(14);
        SetDialogChoiceText(42, 1);
        menu->selected = &menu->icons[OPTIONS];
        menu->state = CLOSE_OPTIONS;
    } else if (CheckButtonRelease(buttons, menu->icons[CLOCK].info->button)) {
        PlayUiSound(SFX_SETTINGS_CLOSE);
        SetPanelMode(14);
        menu->selected = &menu->icons[CLOCK];
        menu->state = CLOSE_OPTIONS;
        menu->pending = OPEN_CLOCK;
    } else if (CheckButtonRelease(buttons, menu->icons[PROFILE].info->button)) {
        PlayUiSound(SFX_SETTINGS_CLOSE);
        SetPanelMode(14);
        menu->selected = &menu->icons[PROFILE];
        menu->state = CLOSE_OPTIONS;
        menu->pending = OPEN_PROFILE;
    } else if (CheckButtonRelease(buttons, menu->icons[TOUCH].info->button)) {
        PlayUiSound(SFX_SETTINGS_CLOSE);
        SetPanelMode(14);
        menu->selected = &menu->icons[TOUCH];
        menu->state = CLOSE_OPTIONS;
        menu->pending = CALIBRATING;
    } else if (CheckButtonRelease(buttons, menu->icons[4].info->button) || ConfirmOn(menu, 4)) {
        SetPanelMode(13);
        menu->selected = &menu->icons[4];
        page = PAGE_LANGUAGE;
    } else if (CheckButtonRelease(buttons, menu->icons[5].info->button) || ConfirmOn(menu, 5)) {
        SetPanelMode(12);
        menu->selected = &menu->icons[5];
        page = PAGE_GBA_SCREEN;
    } else if (CheckButtonRelease(buttons, menu->icons[6].info->button) || ConfirmOn(menu, 6)) {
        SetPanelMode(16);
        menu->selected = &menu->icons[6];
        page = PAGE_BOOT_MODE;
    } else {
        MoveSelection(menu);
    }
    return page;
}

static void CloseOptions(struct SettingsMenu *menu)
{
    int i;

    if (CollapseIcons(&menu->icons[4], 3, &menu->icons[4])) {
        for (i = 0; i < 3; i++)
            (menu->icons + 4)[i].visible = 0;
        menu->state = ROOT;
    }
}

static void OpenClock(struct SettingsMenu *menu)
{
    if (ExpandIcons(&menu->icons[7], 3))
        menu->state = IN_CLOCK;
}

static int SelectClock(struct SettingsMenu *menu)
{
    int page = PAGE_NONE;
    struct TouchButtons *buttons = &menu->buttons;

    if (CheckButtonRelease(buttons, menu->icons[CLOCK].info->button) || DialogChoiceSelected(1) ||
        DownOn(menu, 7) || DownOn(menu, 9)) {
        PlayUiSound(SFX_SETTINGS_CLOSE);
        SetPanelMode(14);
        SetDialogChoiceText(42, 1);
        menu->selected = &menu->icons[CLOCK];
        menu->state = CLOSE_CLOCK;
    } else if (CheckButtonRelease(buttons, menu->icons[OPTIONS].info->button)) {
        PlayUiSound(SFX_SETTINGS_CLOSE);
        SetPanelMode(14);
        menu->selected = &menu->icons[OPTIONS];
        menu->state = CLOSE_CLOCK;
        menu->pending = OPEN_OPTIONS;
    } else if (CheckButtonRelease(buttons, menu->icons[PROFILE].info->button)) {
        PlayUiSound(SFX_SETTINGS_CLOSE);
        SetPanelMode(14);
        menu->selected = &menu->icons[PROFILE];
        menu->state = CLOSE_CLOCK;
        menu->pending = OPEN_PROFILE;
    } else if (CheckButtonRelease(buttons, menu->icons[TOUCH].info->button)) {
        PlayUiSound(SFX_SETTINGS_CLOSE);
        SetPanelMode(14);
        menu->selected = &menu->icons[TOUCH];
        menu->state = CLOSE_CLOCK;
        menu->pending = CALIBRATING;
    } else if (CheckButtonRelease(buttons, menu->icons[7].info->button) || ConfirmOn(menu, 7)) {
        SetPanelMode(11);
        menu->selected = &menu->icons[7];
        page = PAGE_ALARM;
    } else if (CheckButtonRelease(buttons, menu->icons[8].info->button) || ConfirmOn(menu, 8)) {
        SetPanelMode(9);
        menu->selected = &menu->icons[8];
        page = PAGE_DATE;
    } else if (CheckButtonRelease(buttons, menu->icons[9].info->button) || ConfirmOn(menu, 9)) {
        SetPanelMode(10);
        menu->selected = &menu->icons[9];
        page = PAGE_TIME;
    } else {
        MoveSelection(menu);
    }
    return page;
}

static void CloseClock(struct SettingsMenu *menu)
{
    int i;

    if (CollapseIcons(&menu->icons[7], 3, &menu->icons[7])) {
        for (i = 0; i < 3; i++)
            (menu->icons + 7)[i].visible = 0;
        menu->state = ROOT;
    }
}

static void OpenProfile(struct SettingsMenu *menu)
{
    if (ExpandIcons(&menu->icons[10], 4))
        menu->state = IN_PROFILE;
}

static int SelectProfile(struct SettingsMenu *menu)
{
    int page = PAGE_NONE;
    struct TouchButtons *buttons = &menu->buttons;

    if (CheckButtonRelease(buttons, menu->icons[PROFILE].info->button) || DialogChoiceSelected(1) ||
        DownOn(menu, 10) || DownOn(menu, 11) || DownOn(menu, 12)) {
        PlayUiSound(SFX_SETTINGS_CLOSE);
        SetPanelMode(14);
        SetDialogChoiceText(42, 1);
        menu->selected = &menu->icons[PROFILE];
        menu->state = CLOSE_PROFILE;
    } else if (CheckButtonRelease(buttons, menu->icons[OPTIONS].info->button)) {
        PlayUiSound(SFX_SETTINGS_CLOSE);
        SetPanelMode(14);
        menu->selected = &menu->icons[OPTIONS];
        menu->state = CLOSE_PROFILE;
        menu->pending = OPEN_OPTIONS;
    } else if (CheckButtonRelease(buttons, menu->icons[CLOCK].info->button)) {
        PlayUiSound(SFX_SETTINGS_CLOSE);
        SetPanelMode(14);
        menu->selected = &menu->icons[CLOCK];
        menu->state = CLOSE_PROFILE;
        menu->pending = OPEN_CLOCK;
    } else if (CheckButtonRelease(buttons, menu->icons[TOUCH].info->button)) {
        PlayUiSound(SFX_SETTINGS_CLOSE);
        SetPanelMode(14);
        menu->selected = &menu->icons[TOUCH];
        menu->state = CLOSE_PROFILE;
        menu->pending = CALIBRATING;
    } else if (CheckButtonRelease(buttons, menu->icons[10].info->button) || ConfirmOn(menu, 10)) {
        SetPanelMode(5);
        menu->selected = &menu->icons[10];
        page = PAGE_NAME;
    } else if (CheckButtonRelease(buttons, menu->icons[11].info->button) || ConfirmOn(menu, 11)) {
        SetPanelMode(6);
        menu->selected = &menu->icons[11];
        page = PAGE_BIRTHDAY;
    } else if (CheckButtonRelease(buttons, menu->icons[12].info->button) || ConfirmOn(menu, 12)) {
        SetPanelMode(8);
        menu->selected = &menu->icons[12];
        page = PAGE_MESSAGE;
    } else if (CheckButtonRelease(buttons, menu->icons[13].info->button) || ConfirmOn(menu, 13)) {
        SetPanelMode(7);
        menu->selected = &menu->icons[13];
        page = PAGE_THEME;
    } else {
        MoveSelection(menu);
    }
    return page;
}

static void CloseProfile(struct SettingsMenu *menu)
{
    int i;

    if (CollapseIcons(&menu->icons[10], 4, &menu->icons[10])) {
        for (i = 0; i < 4; i++)
            (menu->icons + 10)[i].visible = 0;
        menu->state = ROOT;
    }
}

static void ConfirmQuit(struct SettingsMenu *menu)
{
    if (!DialogActive()) {
        menu->state = ROOT;
    } else if (!DialogClosing()) {
        if (DialogChoiceSelected(0)) {
            PlayUiSound(SFX_ACCEPT);
            menu->frame = 0;
            menu->state = POWER_DOWN;
        } else if (DialogChoiceSelected(1)) {
            PlayUiSound(SFX_CANCEL);
            SetDialogChoiceText(35, 0);
            SetDialogChoiceText(42, 1);
            CloseDialog();
        }
    }
}

static void PowerDown(struct SettingsMenu *menu)
{
    ADVANCE(menu->frame);
    if (menu->frame <= 30) {
        int level = menu->frame * -16 / 30;
        SetMasterBrightness(MAIN_BRIGHTNESS, level);
        SetMasterBrightness(SUB_BRIGHTNESS, level);
    } else {
        RequestPowerOff();
    }
}

static int SpreadGroups(struct SettingsMenu *menu)
{
    int i, done = 1;

    for (i = 0; i < 4; i++) {
        struct Icon *icon = &menu->icons[i];
        const struct IconInfo *info = icon->info;
        if (icon->pos.y > info->end.y) {
            SHIFT_ICON(icon->pos.y, -);
            done = 0;
        } else if (icon->pos.x < info->end.x) {
            SHIFT_ICON(icon->pos.x, +);
            done = 0;
        }
    }
    if (done) {
        for (i = 0; i < 10; i++)
            (menu->icons + 4)[i].visible = 1;
        SettingsMenuState.state = ROOT;
    }
    return done;
}

static int ShowBackground(struct SettingsMenu *menu)
{
    int done = 0;
    int i;

    if (!menu->frame) {
        SetAlphaBlend(SUB_BLEND, 2, 1, 0, 16);
        for (i = 0; i < 14; i++)
            menu->icons[i].visible = 0;
        menu->cursor.visible = 0;
        ADVANCE(menu->frame);
    } else if (menu->frame <= 15) {
        int alpha = menu->frame * 16 / 15;
        SUB_ALPHA = alpha | ((16 - alpha) << 8);
        int scroll = 16 - menu->frame * 16 / 15;
        SUB_SCROLL0 = (scroll << 16) & 0x1ff0000;
        SUB_SCROLL1 = (((scroll + 25) << 16) & 0x1ff0000) | 17;
        ADVANCE(menu->frame);
    } else {
        menu->frame = 0;
        done = 1;
        menu->entered = 1;
    }
    return done;
}

static int ShowIcons(struct SettingsMenu *menu)
{
    int done = 0;
    int i;

    if (!menu->frame) {
        SetAlphaBlend(SUB_BLEND, 0, 2, 0, 16);
        for (i = 0; i < 14; i++)
            menu->icons[i].visible = 1;
        menu->cursor.visible = 1;
        ADVANCE(menu->frame);
    } else if (menu->frame <= 15) {
        int alpha = menu->frame * 16 / 15;
        SUB_ALPHA = alpha | ((16 - alpha) << 8);
        menu->offset = -64 - (menu->frame * -64 / 15);
        ADVANCE(menu->frame);
    } else {
        menu->frame = 0;
        done = 1;
        menu->entered = 1;
    }
    return done;
}

static int HideIcons(struct SettingsMenu *menu)
{
    int done = 0;
    int i;

    if (!menu->frame) {
        SetAlphaBlend(SUB_BLEND, 0, 2, 16, 0);
        ADVANCE(menu->frame);
    } else if (menu->frame <= 15) {
        int alpha = menu->frame * 16 / 15;
        SUB_ALPHA = (16 - alpha) | (alpha << 8);
        menu->offset = (menu->frame * -64 / 15);
        ADVANCE(menu->frame);
    } else {
        for (i = 0; i < 14; i++)
            menu->icons[i].visible = 0;
        menu->cursor.visible = 0;
        menu->frame = 0;
        done = 1;
        menu->exiting = 1;
    }
    return done;
}

static int HideBackground(struct SettingsMenu *menu)
{
    int done = 0;

    if (!menu->frame) {
        SetAlphaBlend(SUB_BLEND, 2, 1, 16, 0);
        ADVANCE(menu->frame);
    } else if (menu->frame <= 15) {
        int alpha = menu->frame * 16 / 15;
        SUB_ALPHA = (16 - alpha) | (alpha << 8);
        int scroll = menu->frame * 16 / 15;
        SUB_SCROLL0 = (scroll << 16) & 0x1ff0000;
        SUB_SCROLL1 = (((scroll + 25) << 16) & 0x1ff0000) | 17;
        ADVANCE(menu->frame);
    } else {
        menu->frame = 0;
        done = 1;
    }
    return done;
}

static void DrawIcons(struct SettingsMenu *menu)
{
    struct SpriteList *sprites = GetSubSpriteList();
    int i;

    if (menu->cursor.visible)
        DrawBlendedCell(sprites, CELLS, 14, menu->cursor.pos.x, menu->cursor.pos.y + menu->offset * 2, 1);
    for (i = 0; i < 14; i++) {
        struct Icon *icon = &menu->icons[i];
        int offset = menu->selected == icon ? menu->offset * 2 : menu->offset;
        if (icon->visible) {
            if (icon->pressed)
                DrawCellModePriority(sprites, CELLS, 15, icon->pos.x, icon->pos.y + offset, 1, 2);
            DrawCellEx(sprites, CELLS, icon->info->cell, icon->pos.x, icon->pos.y + offset, icon->palette, 1, 2);
        }
    }
}

void InitSettingsIcons(void)
{
    int i;

    for (i = 0; i < 14; i++) {
        SettingsMenuState.icons[i].info = &SettingsIconInfo[i];
        SettingsMenuState.icons[i].pos = SettingsMenuState.icons[i].info->start;
        SettingsMenuState.icons[i].visible = 0;
    }
    for (i = 0; i < 4; i++)
        SettingsMenuState.icons[i].visible = 1;
    SettingsMenuState.state = ARRIVING;
    SettingsMenuState.selected = &SettingsMenuState.icons[0];
    SettingsMenuState.offset = 0;
    if (!GetFrameState()->allowShortcut)
        PlayUiSound(SFX_SETTINGS_ENTER);
}

void InitSettingsMenu(void)
{
    int back, panel;

    SettingsMenuState.frame = 0;
    SettingsMenuState.pending = -1;
    SettingsMenuState.entered = 0;
    SettingsMenuState.exiting = 0;
    ResetTouchButtons(&SettingsMenuState.buttons);
    SettingsMenuState.cursor.pos = SettingsMenuState.selected->pos;
    SettingsMenuState.cursor.target = 0;
    SettingsMenuState.cursor.visible = 1;
    PlanCursorRoute(&SettingsMenuState.cursor, SettingsMenuState.icons, SettingsMenuState.selected);

    if (SettingsMenuState.state == ARRIVING || SettingsMenuState.state == CALIBRATING)
        back = 42;
    else
        back = 38;
    SetDialogChoiceText(35, 0);
    SetDialogChoiceText(back, 1);
    ShowFirstChoice();
    ShowSecondChoice();

    SUB_BG1 = (SUB_BG1 & 0x43) | 0x4110;
    SUB_SCROLL1 = (25 << 16) | 17;
    SUB_BG1 = (SUB_BG1 & ~3) | 2;
    SUB_DISPLAY = (SUB_DISPLAY & ~0x1f00) | 0x1300;
    LoadSubObjPalette(Palette5, 0, (u32)Palette5_End - (u32)Palette5);
    LoadSubObjPalette(Palette6 + USER_SETTINGS->profile.theme * 32, 0x1e0, 32);
    switch (SettingsMenuState.state) {
    case IN_OPTIONS: panel = 3; break;
    case IN_CLOCK: panel = 2; break;
    case IN_PROFILE: panel = 1; break;
    default: panel = 14; break;
    }
    SetPanelMode(panel);
}

int ShowSettingsMenu(void)
{
    int done = 0;

    if (SettingsMenuState.state == ARRIVING)
        done = SpreadGroups(&SettingsMenuState);
    else if (!SettingsMenuState.entered)
        ShowBackground(&SettingsMenuState);
    else
        done = ShowIcons(&SettingsMenuState);
    MoveCursor(&SettingsMenuState.cursor, SettingsMenuState.icons, SettingsMenuState.selected);
    UpdateIconColors(&SettingsMenuState);
    DrawIcons(&SettingsMenuState);
    if (done)
        EnableChoiceInput();
    return done;
}

int UpdateSettingsMenu(void)
{
    int page = PAGE_NONE;

    UpdateTouchButtons(&SettingsMenuState.buttons, &ButtonLayouts.settingsMenu);
    switch (SettingsMenuState.state) {
    case ROOT:
    case ARRIVING:
    case CALIBRATING: page = SelectGroup(&SettingsMenuState); break;
    case OPEN_OPTIONS: OpenOptions(&SettingsMenuState); break;
    case IN_OPTIONS: page = SelectOption(&SettingsMenuState); break;
    case CLOSE_OPTIONS: CloseOptions(&SettingsMenuState); break;
    case OPEN_CLOCK: OpenClock(&SettingsMenuState); break;
    case IN_CLOCK: page = SelectClock(&SettingsMenuState); break;
    case CLOSE_CLOCK: CloseClock(&SettingsMenuState); break;
    case OPEN_PROFILE: OpenProfile(&SettingsMenuState); break;
    case IN_PROFILE: page = SelectProfile(&SettingsMenuState); break;
    case CLOSE_PROFILE: CloseProfile(&SettingsMenuState); break;
    case CONFIRM_QUIT: ConfirmQuit(&SettingsMenuState); break;
    case POWER_DOWN: PowerDown(&SettingsMenuState); break;
    }
    MoveCursor(&SettingsMenuState.cursor, SettingsMenuState.icons, SettingsMenuState.selected);
    if (!DialogActive())
        UpdateIconColors(&SettingsMenuState);
    DrawIcons(&SettingsMenuState);
    if (page) {
        PlayUiSound(SFX_SELECT);
        DisableChoiceInput();
        SettingsMenuState.exiting = 0;
        SettingsMenuState.entered = 0;
    }
    return page;
}

int HideSettingsMenu(void)
{
    int done = 0;

    if (!SettingsMenuState.exiting)
        HideIcons(&SettingsMenuState);
    else
        done = HideBackground(&SettingsMenuState);
    MoveCursor(&SettingsMenuState.cursor, SettingsMenuState.icons, SettingsMenuState.selected);
    UpdateIconColors(&SettingsMenuState);
    DrawIcons(&SettingsMenuState);
    if (done)
        SUB_DISPLAY = (SUB_DISPLAY & ~0x1f00) | 0x1100;
    return done;
}
