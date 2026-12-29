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
#define SUB_BLEND ((volatile u32 *)0x04001050)
#define SUB_ALPHA (*(volatile u16 *)0x04001052)

enum { MANUAL, AUTO };
enum { UP = 64, DOWN = 128 };

static const int BootMessageIds[] = { 24, 27, 26, 25 };
static const int BootPalettes[] = { 15, 2 };
static const int BootCursorY[] = { 0, 64 };

static struct {
    int frame, selected, row;
    int y, cursorY;
    fx32 offset[2];
    int waiting, blend, showAuto;
    struct MessageBox text[4];
} BootModeState;

void SetAlphaBlend(volatile u32 *control, unsigned first, unsigned second, unsigned eva, unsigned evb);
void SaveUserSettings(struct UserSettings *settings);

static void DrawBootModes(void)
{
    int offset;

    if (BootModeState.showAuto)
        DrawCellPaletteMode(GetSubSpriteList(), &MenuCells, &CellLayouts.bootMode,
                            4, 0, BootModeState.y + BootModeState.cursorY, -1, 1);

    offset = BootModeState.offset[MANUAL] >> 12;
    DrawMessageSprites(&BootModeState.text[0], 0, BootModeState.y, 0, BootModeState.blend);
    DrawMessageSprites(&BootModeState.text[1], 0, BootModeState.y + offset, 0, BootModeState.blend);
    DrawCellPaletteMode(GetSubSpriteList(), &MenuCells, &CellLayouts.bootMode,
                        2, 0, BootModeState.y + offset, BootPalettes[BootModeState.selected], BootModeState.blend);
    DrawCellPaletteMode(GetSubSpriteList(), &MenuCells, &CellLayouts.bootMode,
                        1, 0, BootModeState.y, BootPalettes[BootModeState.selected], BootModeState.blend);

    if (BootModeState.showAuto) {
        offset = BootModeState.offset[AUTO] >> 12;
        DrawMessageSprites(&BootModeState.text[2], 0, BootModeState.y, 0, 1);
        DrawMessageSprites(&BootModeState.text[3], 0, BootModeState.y + offset, 0, 1);
        DrawCellPaletteMode(GetSubSpriteList(), &MenuCells, &CellLayouts.bootMode,
                            3, 0, BootModeState.y + offset, BootPalettes[!BootModeState.selected], 1);
        DrawCellPaletteMode(GetSubSpriteList(), &MenuCells, &CellLayouts.bootMode,
                            0, 0, BootModeState.y, BootPalettes[!BootModeState.selected], 1);
    }
}

static void HandleBootModeInput(void)
{
    int button = -1;
    int previous = BootModeState.selected;

    if (GetTouchState() == 1) {
        int x = GetTouchX();
        int y = GetTouchY();
        button = HitTestButtons(&ButtonLayouts.bootMode, x, y);
    }

    /* Hit box 0 is the lower row, while the saved value 0 means Manual.
     * 触摸区域 0 在下排，保存值 0 则代表上排的手动模式。 */
    if (BootModeState.selected && (KeysPressed(UP) || button == 1))
        BootModeState.selected = MANUAL;
    else if (!BootModeState.selected && (KeysPressed(DOWN) || button == 0))
        BootModeState.selected = AUTO;
    if (previous != BootModeState.selected)
        PlayUiSound(SFX_FOCUS);

    if (DialogChoiceSelected(0)) {
        BOOT_SHARED->settingsInvalid = 0;
        USER_SETTINGS->autoBoot = BootModeState.selected;
        SaveUserSettings(USER_SETTINGS);
        if (BootModeState.selected)
            ShowDialog(76, 0);
        else
            ShowDialog(87, 0);
        BootModeState.waiting = 1;
        PlayUiSound(SFX_CONFIRM);
        HideFirstChoice();
        HideSecondChoice();
    } else if (DialogChoiceSelected(1)) {
        PlayUiSound(SFX_CANCEL);
        BootModeState.waiting = 1;
    }
}

static int BootWaitForDialog(void)
{
    int page = PAGE_NONE;

    if (!DialogActive())
        page = PAGE_SETTINGS;
    return page;
}

void InitBootModeMenu(void)
{
    volatile u32 clear = 0;
    int i;
    struct TextContext *context;

    MIi_CpuClearFast(clear, &BootModeState, sizeof(BootModeState));
    BootModeState.selected = USER_SETTINGS->autoBoot;
    BootModeState.offset[AUTO] = 48 << 12;
    BootModeState.offset[MANUAL] = 48 << 12;
    BootModeState.cursorY = BootCursorY[BootModeState.selected];
    BootModeState.blend = 1;
    SUB_DISPLAY = (SUB_DISPLAY & ~0x1f00) | 0x1100;
    SetAlphaBlend(SUB_BLEND, 0, 1, 0, 16);
    context = ResetSubTextContext();
    for (i = 0; i < 4; i++)
        InitMessageBox(context, &BootModeState.text[i], &TextLayouts.bootMode, BootMessageIds[i]);
    SetDialogChoiceText(31, 0);
    SetDialogChoiceText(39, 1);
}

int ShowBootModeMenu(void)
{
    int done = 0;

    /* Bring in Manual first. Input stays disabled until Auto is also visible.
     * 先显示手动模式，自动模式进入后才允许操作。 */
    if (++BootModeState.frame <= 15 || BootModeState.offset[BootModeState.row] > 500) {
        if (BootModeState.frame <= 15) {
            int a = BootModeState.frame * 16 / 15;
            SUB_ALPHA = a | ((16 - a) << 8);
        }
        BootModeState.offset[BootModeState.row] = (BootModeState.offset[BootModeState.row] * 2500) >> 12;
    } else if (BootModeState.row == MANUAL) {
        BootModeState.blend = 0;
        BootModeState.offset[MANUAL] = 0;
        BootModeState.showAuto = 1;
        BootModeState.frame = 0;
        BootModeState.row++;
    } else {
        EnableChoiceInput();
        done = 1;
        BootModeState.blend = 1;
        BootModeState.offset[AUTO] = 0;
        BootModeState.frame = 0;
    }
    DrawBootModes();
    return done;
}

int UpdateBootModeMenu(void)
{
    int page = PAGE_NONE;

    if (BootModeState.cursorY < BootCursorY[BootModeState.selected])
        BootModeState.cursorY += 16;
    else if (BootModeState.cursorY > BootCursorY[BootModeState.selected])
        BootModeState.cursorY -= 16;
    switch (BootModeState.waiting) {
    case 0:
        HandleBootModeInput();
        break;
    case 1:
        page = BootWaitForDialog();
        break;
    }

    DrawBootModes();
    if (page)
        DisableChoiceInput();
    return page;
}

int HideBootModeMenu(void)
{
    int done = 0;

    if (++BootModeState.frame <= 15) {
        int a = BootModeState.frame * 16 / 15;
        SUB_ALPHA = (16 - a) | (a << 8);
        BootModeState.y += 4;
    } else {
        done = 1;
    }
    DrawBootModes();
    return done;
}
