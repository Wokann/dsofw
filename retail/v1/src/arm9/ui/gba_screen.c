#include "nitro/mi.h"
#include "boot_shared.h"
#include "ui_sound.h"
#include "button_layouts.h"
#include "cell_layouts.h"
#include "dialog.h"
#include "fixed_math.h"
#include "input.h"
#include "message_box.h"
#include "messages.h"
#include "settings_pages.h"
#include "text_layouts.h"
#include "ui_controls.h"
#include "ui_flags.h"
#include "user_settings.h"

#define SUB_DISPLAY (*(volatile u32 *)0x04001000)
#define SUB_BG(n) (*(volatile u16 *)(0x04001008 + 2 * (n)))
#define SUB_SCROLL(n) (*(volatile u32 *)(0x04001010 + 4 * (n)))
#define SUB_BLEND ((volatile u32 *)0x04001050)
#define SUB_ALPHA (*(volatile u16 *)0x04001052)

enum { TOP_SCREEN, TOUCH_SCREEN };
enum { UP = 64, DOWN = 128 };
enum { SLIDE_IN, SHOW_CHOICES, HIDE_CHOICES, SLIDE_OUT };

static const int LabelIds[] = { 101, 100 };
static const int ConfirmationIds[] = { 92, 78 };
static const int CursorY[] = { 0, 64 };

static struct {
    int frame, selected, waiting, phase;
    fx32 y, x;
    int cursorY, scrollY;
    int visible, blend, showScreens;
    struct MessageBox labels[2];
} GbaScreenState;

void SetAlphaBlend(volatile u32 *control, unsigned first, unsigned second, unsigned eva, unsigned evb);
void SaveUserSettings(struct UserSettings *settings);

static void DrawGbaScreen(void)
{
    int x = GbaScreenState.x >> 12;
    int y = GbaScreenState.y >> 12;
    int mode = GbaScreenState.blend ? 1 : 0;
    int palette[2];
    int i;

    if (GbaScreenState.selected == TOP_SCREEN) {
        palette[0] = 15;
        palette[1] = 2;
    } else {
        palette[0] = 2;
        palette[1] = 15;
    }

    if (GbaScreenState.visible) {
        DrawCellPaletteMode(GetSubSpriteList(), &MenuCells, &CellLayouts.gbaScreen,
                            4, x, y + GbaScreenState.cursorY, -1, mode);
        for (i = 0; i < 2; i++)
            DrawMessageSprites(&GbaScreenState.labels[i], x, y, 0, mode);
        DrawCellPaletteMode(GetSubSpriteList(), &MenuCells, &CellLayouts.gbaScreen,
                            0, x, y, palette[0], mode);
        DrawCellPaletteMode(GetSubSpriteList(), &MenuCells, &CellLayouts.gbaScreen,
                            1, x, y, palette[1], mode);
        if (GbaScreenState.showScreens) {
            DrawCellPaletteMode(GetSubSpriteList(), &MenuCells, &CellLayouts.gbaScreen,
                                2, 0, y, palette[0], mode);
            DrawCellPaletteMode(GetSubSpriteList(), &MenuCells, &CellLayouts.gbaScreen,
                                3, 0, y, palette[1], mode);
        }
    }
    SUB_SCROLL(2) = ((u32)-GbaScreenState.scrollY << 16) & 0x01ff0000;
    SUB_SCROLL(3) = ((u32)-y << 16) & 0x01ff0000;
}

static void SlideIn(void)
{
    /* BG3 slides in vertically before the labels enter from the right.
     * 先让 BG3 从下方滑入，再从右侧移入文字。 */
    if (++GbaScreenState.frame <= 15 || GbaScreenState.y > 500) {
        if (GbaScreenState.frame <= 15) {
            int a = GbaScreenState.frame * 16 / 15;
            SUB_ALPHA = a | ((16 - a) << 8);
        }
        GbaScreenState.y = (GbaScreenState.y * 2500) >> 12;
    } else {
        SUB_DISPLAY = (SUB_DISPLAY & ~0x1f00) | 0x1d00;
        SetAlphaBlend(SUB_BLEND, 4, 9, 0, 16);
        GbaScreenState.visible = 1;
        GbaScreenState.y = 0;
        GbaScreenState.frame = 0;
        GbaScreenState.phase = SHOW_CHOICES;
    }
}

static int ShowChoices(void)
{
    int done = 0;

    if (++GbaScreenState.frame <= 15 || GbaScreenState.x > 500) {
        if (GbaScreenState.frame <= 15) {
            int a = GbaScreenState.frame * 16 / 15;
            SUB_ALPHA = a | ((16 - a) << 8);
        }
        GbaScreenState.x = (GbaScreenState.x * 2500) >> 12;
    } else {
        GbaScreenState.blend = 0;
        GbaScreenState.x = 0;
        GbaScreenState.frame = 0;
        GbaScreenState.phase = HIDE_CHOICES;
        done = 1;
    }
    return done;
}

static void HandleScreenInput(void)
{
    int button = -1;
    int previous = GbaScreenState.selected;

    if (GetTouchState() == 1) {
        int x = GetTouchX();
        int y = GetTouchY();
        button = HitTestButtons(&ButtonLayouts.gbaScreen, x, y);
    }
    /* The console picture and the labels use different vertical spacing.
     * 主机示意图和右侧文字的选区间距分别是 56 和 64 像素。 */
    if (KeysPressed(UP) || button == 0 || button == 3) {
        GbaScreenState.scrollY = 0;
        GbaScreenState.selected = TOP_SCREEN;
    } else if (KeysPressed(DOWN) || button == 1 || button == 2) {
        GbaScreenState.scrollY = 56;
        GbaScreenState.selected = TOUCH_SCREEN;
    }
    if (previous != GbaScreenState.selected)
        PlayUiSound(SFX_FOCUS);

    /* Save only on confirmation. Cancel returns to settings without writing.
     * 确认时才保存，取消则直接返回设置菜单。 */
    if (DialogChoiceSelected(0)) {
        BOOT_SHARED->settingsInvalid = 0;
        USER_SETTINGS->gbaOnTouchScreen = GbaScreenState.selected;
        SaveUserSettings(USER_SETTINGS);
        ShowDialog(ConfirmationIds[GbaScreenState.selected], 0);
        GbaScreenState.waiting = 1;
        PlayUiSound(SFX_CONFIRM);
        HideFirstChoice();
        HideSecondChoice();
    } else if (DialogChoiceSelected(1)) {
        PlayUiSound(SFX_CANCEL);
        GbaScreenState.waiting = 1;
    }
}

static int WaitForDialog(void)
{
    int page = PAGE_NONE;

    if (!DialogActive())
        page = PAGE_SETTINGS;
    return page;
}

static void HideChoices(void)
{
    if (++GbaScreenState.frame <= 15) {
        int a = GbaScreenState.frame * 16 / 15;
        SUB_ALPHA = (16 - a) | (a << 8);
    } else {
        SUB_DISPLAY = (SUB_DISPLAY & ~0x1f00) | 0x1900;
        SetAlphaBlend(SUB_BLEND, 8, 1, 16, 0);
        GbaScreenState.blend = 1;
        GbaScreenState.showScreens = 0;
        GbaScreenState.frame = 0;
        GbaScreenState.phase = SLIDE_OUT;
    }
}

static int SlideOut(void)
{
    int done = 0;

    if (++GbaScreenState.frame <= 15) {
        int a = GbaScreenState.frame * 16 / 15;
        SUB_ALPHA = (16 - a) | (a << 8);
        GbaScreenState.y += 4 << 12;
    } else {
        done = 1;
    }
    return done;
}

void InitGbaScreen(void)
{
    volatile u32 clear = 0;
    int i;
    struct TextContext *context;

    MIi_CpuClearFast(clear, &GbaScreenState, sizeof(GbaScreenState));
    GbaScreenState.selected = USER_SETTINGS->gbaOnTouchScreen;
    GbaScreenState.y = 48 << 12;
    GbaScreenState.x = 48 << 12;
    GbaScreenState.cursorY = CursorY[GbaScreenState.selected];
    if (GbaScreenState.selected == TOP_SCREEN)
        GbaScreenState.scrollY = 0;
    else
        GbaScreenState.scrollY = 56;
    GbaScreenState.blend = 1;
    GbaScreenState.showScreens = 1;

    SUB_BG(2) = (SUB_BG(2) & 0x43) | 0x610;
    SUB_BG(2) = (SUB_BG(2) & ~3) | 1;
    SUB_SCROLL(2) = 0;
    SUB_BG(3) = (SUB_BG(3) & 0x43) | 0x710;
    SUB_BG(3) = (SUB_BG(3) & ~3) | 1;
    SUB_SCROLL(3) = 0;
    SUB_DISPLAY = (SUB_DISPLAY & ~0x1f00) | 0x1900;
    SetAlphaBlend(SUB_BLEND, 8, 1, 0, 16);
    context = ResetSubTextContext();
    for (i = 0; i < 2; i++)
        InitMessageBox(context, &GbaScreenState.labels[i], &TextLayouts.gbaScreen, LabelIds[i]);
    SetDialogChoiceText(31, 0);
    SetDialogChoiceText(39, 1);
}

int ShowGbaScreen(void)
{
    int done = 0;

    switch (GbaScreenState.phase) {
    case SLIDE_IN:
        SlideIn();
        break;
    case SHOW_CHOICES:
        done = ShowChoices();
        break;
    }
    DrawGbaScreen();
    if (done)
        EnableChoiceInput();
    return done;
}

int UpdateGbaScreen(void)
{
    int page = PAGE_NONE;

    if (GbaScreenState.cursorY < CursorY[GbaScreenState.selected])
        GbaScreenState.cursorY += 16;
    else if (GbaScreenState.cursorY > CursorY[GbaScreenState.selected])
        GbaScreenState.cursorY -= 16;

    switch (GbaScreenState.waiting) {
    case 0:
        HandleScreenInput();
        break;
    case 1:
        page = WaitForDialog();
        break;
    }
    DrawGbaScreen();
    if (page)
        DisableChoiceInput();
    return page;
}

int HideGbaScreen(void)
{
    int done = 0;

    switch (GbaScreenState.phase) {
    case HIDE_CHOICES:
        HideChoices();
        break;
    case SLIDE_OUT:
        done = SlideOut();
        break;
    }
    DrawGbaScreen();
    if (done)
        SUB_DISPLAY = (SUB_DISPLAY & ~0x1f00) | 0x1100;
    return done;
}
