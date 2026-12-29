#include "nitro/mi.h"
#include "arm9/cache.h"
#include "button_layouts.h"
#include "ui_sound.h"
#include "cell_layouts.h"
#include "dialog.h"
#include "dialog_panel.h"
#include "text_layouts.h"
#include "ui_controls.h"
#include "ui_flags.h"

enum { TIMED, WITH_CHOICES, YES_NO };
enum { OPENING, WAITING, CLOSING };
enum { KEY_A = 1, KEY_B = 2, KEY_RIGHT = 16, KEY_LEFT = 32 };

#define DIALOG_CELLS &MenuCells, &CellLayouts.dialog
#define SUB_BG3 (*(volatile unsigned short *)0x0400100e)

struct DialogPanel DialogPanel;

unsigned short *GetSubTilemap(void);
void UploadSubTilemap(int layer);

void InitDialogTilemap(void)
{
    volatile unsigned long blank;
    unsigned short *map;
    SUB_BG3 = (SUB_BG3 & 0x43) | 0x810;
    map = GetSubTilemap();
    blank = 0x005f005f;
    MIi_CpuClearFast(blank, map, 32 * 24 * sizeof(*map));
    CleanDataCacheRange(GetSubTilemap(), 32 * 24 * sizeof(*map));
    UploadSubTilemap(8);
}

void ResetDialogPanel(void)
{
    DialogPanel.y = 120;
    DialogPanel.message = -1;
    DialogPanel.textY = 0;
    DialogPanel.frameY = 0;
    DialogPanel.offset = 0;
    DialogPanel.frames = 0;
    DialogPanel.style = TIMED;
    DialogPanel.phase = OPENING;
    DialogPanel.target = 0;
    DialogPanel.closing = 0;
    ResetTouchButtons(&DialogPanel.buttons);
}

void InitDialogText(void *context)
{
    InitMessageBox(context, &DialogPanel.body, &TextLayouts.dialog, 93);
    InitLayoutText(context, &DialogPanel.noLabel, &TextLayouts.dialog, 1);
    InitLayoutText(context, &DialogPanel.yesLabel, &TextLayouts.dialog, 2);
    DrawMessage(&DialogPanel.noLabel, &TextLayouts.dialog, 53);
    DrawMessage(&DialogPanel.yesLabel, &TextLayouts.dialog, 54);
}

void DrawDialogPanel(void)
{
    if (DialogPanel.message < 0)
        return;
    if (DialogPanel.style == YES_NO) {
        int palette;
        DrawCell(GetSubSpriteList(), DIALOG_CELLS, 4, DialogPanel.offset, DialogPanel.y);
        DrawMessageSprites(&DialogPanel.noLabel, 0, DialogPanel.y, 0, 0);
        DrawMessageSprites(&DialogPanel.yesLabel, 0, DialogPanel.y, 0, 0);
        palette = GetButtonPalette(&DialogPanel.buttons, 1);
        DrawCellPalette(GetSubSpriteList(), DIALOG_CELLS, 2, 0, DialogPanel.y, palette);
        palette = GetButtonPalette(&DialogPanel.buttons, 0);
        DrawCellPalette(GetSubSpriteList(), DIALOG_CELLS, 3, 0, DialogPanel.y, palette);
    }
    DrawMessageSprites(&DialogPanel.body, 0, DialogPanel.y + DialogPanel.textY, 0, 0);
    DrawCell(GetSubSpriteList(), DIALOG_CELLS, 1, 0, DialogPanel.y + DialogPanel.frameY);
    DrawCell(GetSubSpriteList(), DIALOG_CELLS, 0, 0, DialogPanel.y + DialogPanel.textY);
}

static void OpenDialog(int id, int style)
{
    DisableChoiceInput();
    ResetDialogPanel();
    DialogPanel.message = id;
    DialogPanel.style = style;
    if (style == YES_NO) {
        DialogPanel.textY = -14;
        DialogPanel.frameY = 8;
    }
}

void ShowDialog(int id, int style)
{
    OpenDialog(id, style);
    DrawMessage(&DialogPanel.body, &TextLayouts.dialog, DialogPanel.message);
}

void ShowDialogText(int id, int style, const unsigned short *text)
{
    OpenDialog(id, style);
    DrawMessageText(&DialogPanel.body, text);
}

void CloseDialog(void)
{
    DialogPanel.closing = 1;
}

int DialogClosing(void)
{
    return DialogPanel.closing;
}

int DialogActive(void)
{
    return DialogPanel.message != -1;
}

void UpdateDialogPanel(void)
{
    MoveDialogPanel();
    if (DialogPanel.message < 0)
        return;

    switch (DialogPanel.phase) {
    case OPENING:
        if (++DialogPanel.frames <= 15) {
            DialogPanel.y = (15 - DialogPanel.frames) * 120 / 15;
        } else {
            if (DialogPanel.style == WITH_CHOICES)
                EnableChoiceInput();
            DialogPanel.frames = 0;
            DialogPanel.phase = WAITING;
        }
        break;
    case WAITING:
        /* Timed messages close automatically. Other styles wait at least 30 frames.
         * 定时提示自动关闭，另外两种样式至少等待 30 帧才响应关闭请求。 */
        if (DialogPanel.style == TIMED) {
            if (++DialogPanel.frames > 120) {
                DialogPanel.frames = 0;
                DialogPanel.phase = CLOSING;
            }
        } else if (DialogPanel.style == WITH_CHOICES) {
            DialogPanel.frames++;
            if (DialogPanel.closing) {
                DisableChoiceInput();
                if (DialogPanel.frames > 30) {
                    DialogPanel.frames = 0;
                    DialogPanel.phase = CLOSING;
                }
            }
        } else if (DialogPanel.style == YES_NO) {
            if (++DialogPanel.frames > 30 && DialogPanel.closing) {
                DialogPanel.frames = 0;
                DialogPanel.phase = CLOSING;
            }
        }
        break;
    case CLOSING:
        if (++DialogPanel.frames <= 15) {
            DialogPanel.y = 120 - (15 - DialogPanel.frames) * 120 / 15;
        } else {
            EnableChoiceInput();
            ResetDialogPanel();
        }
        break;
    }
}

int ReadDialogChoice(void)
{
    /* A confirms the highlighted label. B always selects No.
     * A 确认当前选项，B 始终选择“否”。 */
    int result = -1;
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    if (DialogPanel.style == YES_NO) {
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    /* Ignore input while the panel opens or closes. / 弹窗展开和收起时忽略输入。 */
    if (DialogPanel.style == YES_NO && DialogPanel.phase == WAITING) {
#endif
        int confirm = 0, cancel = 0;
        UpdateTouchButtons(&DialogPanel.buttons, &ButtonLayouts.dialog);
        if (CheckButtonRelease(&DialogPanel.buttons, 1)) {
            DialogPanel.target = 1;
            confirm = 1;
        } else if (CheckButtonRelease(&DialogPanel.buttons, 0)) {
            DialogPanel.target = 0;
            cancel = 1;
        }

        if (KeysPressed(KEY_LEFT)) {
            DialogPanel.target = 0;
            PlayUiSound(SFX_FOCUS);
        } else if (KeysPressed(KEY_RIGHT)) {
            DialogPanel.target = 1;
            PlayUiSound(SFX_FOCUS);
        } else if (KeysPressed(KEY_A) || confirm) {
            result = DialogPanel.target;
        } else if (KeysPressed(KEY_B) || cancel) {
            result = 0;
        }
    }
    return result;
}

void RefreshDialogChoices(void)
{
    DrawMessage(&DialogPanel.noLabel, &TextLayouts.dialog, 53);
    DrawMessage(&DialogPanel.yesLabel, &TextLayouts.dialog, 54);
}

int GetDialogPhase(void)
{
    return DialogPanel.phase;
}
