#include "nitro/mi.h"
#include "types.h"
#include "system_language.h"
#include "graphics_resources.h"
#include "ui_sound.h"
#include "bg_control.h"
#include "text_layouts.h"
#include "chat_editor.h"
#include "chat_canvas.h"
#include "chat_members.h"
#include "pictochat.h"
#include "button_layouts.h"
#include "cell_layouts.h"
#include "font.h"
#include "graphics_load.h"
#include "input.h"
#include "messages.h"
#include "ui_controls.h"
#include "room_wireless.h"
#include "utf16.h"

#define SUB_DISPLAY (*(volatile u32 *)0x04001000)
#define SUB_WINOUT (*(volatile u16 *)0x0400104a)
#define SUB_BLEND ((volatile u16 *)0x04001050)
#define EDITOR_CELL &ChatCells, &CellLayouts.menuIcons

struct MessageBox KeyPreview, ProfileButton, SenderName, NoticeButton;
u16 EditorKeyboardMap[32][32];

void SetBrightnessBlend(volatile u16 *control, unsigned targets, int amount);
int RequestPowerOff(void);
const u8 *GetChatPalette(const u8 *palette, int color);
void SetEditorOverlay(int active);
void ChangeEditorState(struct ChatEditor *editor);
void HideChatNotice(void);
void UpdateChatNotice(void);
void ShowChatNotice(void);
void HideChatProfile(void);
void UpdateChatProfile(void);
void ShowChatProfile(void);

void *ZeroBytes(void *dst, unsigned size);

static inline void SetOutsideWindow(int layers, int blend)
{
    int value = (SUB_WINOUT & ~0x3f) | layers;
    if (blend)
        value |= 0x20;
    SUB_WINOUT = value;
}

static inline void SetObjectWindow(int layers, int blend)
{
    int value = (SUB_WINOUT & ~0x3f00) | (layers << 8);
    if (blend)
        value |= 0x2000;
    SUB_WINOUT = value;
}

static inline void ClearOverlay(void)
{
    volatile u32 zero = 0;
    MIi_CpuClearFast(zero, EditorCanvas.scratch.pixels, EditorCanvas.bytes);
}

static inline void DrawEditorButton(int cell, int button)
{
    DrawFixedCellPalette(GetSubSpriteList(), EDITOR_CELL, cell, GetChatButtonPalette(button, 0));
}

int GetChatButtonPalette(int button, int selected)
{
    int idle, over, away;
    if (selected) {
        idle = 6;
        over = 7;
        away = 0;
    } else {
        idle = 0;
        over = 6;
        away = 7;
    }
    if (TouchPressed() && Editor.pressed != -1) {
        int current = HitTestButtons(&ButtonLayouts.network, GetTouchX(), GetTouchY());
        if (button == current)
            return over;
        if (Editor.pressed == button)
            return away;
    }
    return idle;
}

#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    struct TabOffsets { int values[3]; };
    struct TabOffsets JapaneseOffsets = { { 17, 17, -34 } };
#endif

void DrawEditorControls(void)
{
    u16 text[2];
    struct KeyCorner corner[4];
    int palette;
    GetKeyCorners(corner);
    if (GetKeyPreview()) {
        text[0] = GetKeyPreview();
        text[1] = 0;
        DrawMessageText(&KeyPreview, text);
        DrawMessageSprites(&KeyPreview, GetTouchX(), GetTouchY(), 0, 0);
    }
    DrawCell(GetSubSpriteList(), EDITOR_CELL, 29, corner[0].x, corner[0].y);
    DrawCell(GetSubSpriteList(), EDITOR_CELL, 30, corner[1].x, corner[1].y);
    DrawCell(GetSubSpriteList(), EDITOR_CELL, 31, corner[2].x, corner[2].y);
    DrawCell(GetSubSpriteList(), EDITOR_CELL, 32, corner[3].x, corner[3].y);
    if (CanSendChatMessage()) {
        DrawEditorButton(1, 0);
        DrawEditorButton(2, 0);
    }
    DrawEditorButton(0, 0);
    DrawEditorButton(3, 1);
    DrawEditorButton(4, 2);
    DrawEditorButton(17, 14);
    DrawEditorButton(5, 3);
    DrawEditorButton(6, 4);
    palette = EditorCanvas.tool == 2 ? 6 : 0;
    DrawFixedCellPalette(GetSubSpriteList(), EDITOR_CELL, 7, palette);
    palette = EditorCanvas.tool == 3 ? 6 : 0;
    DrawFixedCellPalette(GetSubSpriteList(), EDITOR_CELL, 8, palette);
    palette = EditorCanvas.shape == 0 ? 6 : 0;
    DrawFixedCellPalette(GetSubSpriteList(), EDITOR_CELL, 10, palette);
    palette = EditorCanvas.shape == 1 ? 6 : 0;
    DrawFixedCellPalette(GetSubSpriteList(), EDITOR_CELL, 9, palette);
    {
        /* Japanese moves the third tab above the first two.
         * 日语界面将第三个标签移到前两个上方。 */
    #if FW_REGION == INTL && FW_INTL_VERSION < 3
        int japanese[3] = { 17, 17, -34 };
        int other[3];
        int *offsets;
        ZeroBytes(other, sizeof(other));
        offsets = SYSTEM_LANGUAGE == JAPANESE ? japanese : other;
    #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
        struct TabOffsets japanese = JapaneseOffsets;
        int other[3];
        int *offsets;
        ZeroBytes(other, sizeof(other));
        offsets = SYSTEM_LANGUAGE == JAPANESE ? japanese.values : other;
    #endif

        palette = GetChatKeyboardPage() == 0 ? 6 : 0;
        DrawCellPalette(GetSubSpriteList(), EDITOR_CELL, 11, 0, offsets[0], palette);
        palette = GetChatKeyboardPage() == 2 ? 6 : 0;
        DrawCellPalette(GetSubSpriteList(), EDITOR_CELL, 12, 0, offsets[1], palette);
        palette = GetChatKeyboardPage() == 1 ? 6 : 0;
        DrawCellPalette(GetSubSpriteList(), EDITOR_CELL, 13, 0, offsets[2], palette);
    }
    palette = GetChatKeyboardPage() == 3 ? 6 : 0;
    DrawFixedCellPalette(GetSubSpriteList(), EDITOR_CELL, 14, palette);
    palette = GetChatKeyboardPage() == 4 ? 6 : 0;
    DrawFixedCellPalette(GetSubSpriteList(), EDITOR_CELL, 15, palette);
    DrawFixedCellPalettePriority(GetSubSpriteList(), EDITOR_CELL, 16, 6, 3);
    DrawFixedCellMode(GetSubSpriteList(), EDITOR_CELL, 16, 2);
    DrawFixedCellPalette(GetSubSpriteList(), EDITOR_CELL, 27, 0);
    DrawFixedCellPalette(GetSubSpriteList(), EDITOR_CELL, 28, 0);
}

void UpdateChatEditor(void)
{
    struct ChatCanvas *canvas = &EditorCanvas;
    ChangeEditorState(&Editor);
    if (IsChatScreenActive() && Editor.state == EDITING && GetChatExitAction())
        Editor.state = OPEN_NOTICE;
    switch (Editor.state) {
    case EDITING:
        CheckCanvasTouch(canvas);
        HandleEditorTouch(canvas);
        UpdateKeyboardInput();
        HandleChatKey(canvas, GetKeyboardCharacter());
        break;
    case PROFILE:
        UpdateChatProfile();
        break;
    case NOTICE:
        UpdateChatNotice();
        break;
    }
    if (Editor.state == EDITING)
        DrawSenderName();
    DrawMemberLabels();
    DrawEditorControls();
    if (Editor.state == EDITING && Editor.pressed == -1 && !IsKeyHeld())
        UpdateChatStroke(canvas, 0);
    /* Profiles and notices use the scratch layer, leaving the drawing intact.
     * 资料与提示窗口只显示临时图层，保留正在编辑的笔迹和文字。 */
    if (Editor.state == EDITING) {
        MIi_CpuCopyFast(canvas->ink.pixels, canvas->backup, canvas->bytes);
        MergeChatText(canvas->backup, canvas->text.pixels, canvas->bytes);
        MIi_CpuCopyFast(canvas->backup, canvas->display, canvas->bytes);
    } else {
        MIi_CpuCopyFast(canvas->scratch.pixels, canvas->display, canvas->bytes);
    }
}

void UploadChatEditor(void)
{
    UploadChatCanvas(&EditorCanvas);
    LoadSubBg2Tiles(GetKeyboardTiles(), 0, GetKeyboardTileSize());
}

void ShowChatProfile(void)
{
    struct CellAxis pos[2];
    u16 text[14];
    PlayUiSound(SFX_TAP);
    LoadSenderPalette(Editor.color);
    pos[0].origin = pos[1].origin = pos[0].align = pos[1].align = 0;
    ClearOverlay();
    /* Two rows of 13 UTF-16 units. 个人签名分两行，每行 13 个 UTF-16 码元。 */
    text[13] = 0;
    pos[0].position = 26;
    pos[1].position = 18;
    Utf16StrNCpy(text, Editor.message, 13);
    DrawMultilineText(GetDefaultFont(), &EditorCanvas.scratch.surface, pos[0], pos[1], 1, 3, text, 1);
    pos[1].position += 16;
    Utf16StrNCpy(text, Editor.message + 13, 13);
    DrawMultilineText(GetDefaultFont(), &EditorCanvas.scratch.surface, pos[0], pos[1], 1, 3, text, 1);
    DrawMessageText(&SenderName, Editor.name);
    Editor.pressed = -1;
    SetEditorOverlay(1);
}

void UpdateChatProfile(void)
{
    int button = HitTestButtons(&ButtonLayouts.network, GetTouchX(), GetTouchY());
    switch (GetTouchState()) {
    case 1:
        if (button == OK_BUTTON)
            Editor.pressed = button;
        break;
    case 3:
        if (button == Editor.pressed && button == OK_BUTTON)
            Editor.state = CLOSE_PROFILE;
        Editor.pressed = -1;
        break;
    }
    if (KeysPressed(1))
        Editor.state = CLOSE_PROFILE;
    DrawMessageSprites(&ProfileButton, 0, 0, 0, 0);
    DrawFixedCellPalette(GetSubSpriteList(), EDITOR_CELL, 25, GetChatButtonPalette(OK_BUTTON, 1));
    DrawSenderName();
}

void HideChatProfile(void)
{
    PlayUiSound(SFX_TAP);
    LoadSenderPalette(GetUserTheme());
    DrawMessageText(&SenderName, CopyUserName());
    ClearOverlay();
    Editor.pressed = -1;
    SetEditorOverlay(0);
}

void ShowChatNotice(void)
{
    struct CellAxis pos[2];
    u16 text[256];
    pos[0].origin = pos[1].origin = pos[0].align = pos[1].align = 0;
    ClearOverlay();
    pos[0].position = 26;
    pos[1].position = 2;
    switch (GetRoomNetworkState()) {
    case ROOM_ERROR: Utf16StrCpy(text, GetMessage(59)); break;
    case ROOM_REJECTED: FormatRoomNotice(text, *GetRoomSelection()); break;
    case ROOM_FAILED: Utf16StrCpy(text, GetMessage(61)); break;
    default: Utf16StrCpy(text, GetMessage(59)); break;
    }
    DrawMultilineText(GetDefaultFont(), &EditorCanvas.scratch.surface, pos[0], pos[1], 1, 4, text, 1);
    Editor.pressed = -1;
    PlayUiSound(SFX_PANEL_CHANGE);
    SetEditorOverlay(1);
}

void UpdateChatNotice(void)
{
    int button = HitTestButtons(&ButtonLayouts.network, GetTouchX(), GetTouchY());
    switch (GetTouchState()) {
    case 1:
        if (button == OK_BUTTON)
            Editor.pressed = button;
        break;
    case 3:
        if (button == Editor.pressed && button == OK_BUTTON) {
            if (GetChatExitAction() == 2)
                RequestPowerOff();
            else
                Editor.state = CLOSE_NOTICE;
        }
        Editor.pressed = -1;
        break;
    }
    if (KeysPressed(1)) {
        if (GetChatExitAction() == 2)
            RequestPowerOff();
        else
            Editor.state = CLOSE_NOTICE;
    }
    DrawMessageSprites(&NoticeButton, 0, 0, 0, 0);
    DrawFixedCellPalette(GetSubSpriteList(), EDITOR_CELL, 25, GetChatButtonPalette(OK_BUTTON, 1));
    if (Editor.state == CLOSE_NOTICE)
        FinishRoomExit(1);
}

void HideChatNotice(void)
{
    Editor.pressed = -1;
    ClearOverlay();
    SetEditorOverlay(0);
}

void ChangeEditorState(struct ChatEditor *editor)
{
    switch (editor->state) {
    case EDITING:
    case EXITING:
    case PROFILE:
    case NOTICE:
        break;
    case OPEN_PROFILE:
        ShowChatProfile();
        editor->state = PROFILE;
        break;
    case CLOSE_PROFILE:
        HideChatProfile();
        editor->state = EDITING;
        break;
    case OPEN_NOTICE:
        ShowChatNotice();
        editor->state = NOTICE;
        break;
    case CLOSE_NOTICE:
        HideChatNotice();
        editor->state = EXITING;
        break;
    }
}

void SelectChatMember(void)
{
    struct MemberLabel *label = FindMemberAtX(GetTouchX());
    if (label) {
        Editor.name = label->name;
        Editor.message = label->message;
        Editor.color = label->color;
        Editor.state = OPEN_PROFILE;
    }
}

void SetEditorOverlay(int active)
{
    if (active) {
        SUB_DISPLAY = (SUB_DISPLAY & ~0xe000) | 0x8000;
        SetOutsideWindow(0x1f, 1);
        SetObjectWindow(0x1f, 0);
        SetBrightnessBlend(SUB_BLEND, 0x3f, -7);
    } else {
        SetOutsideWindow(0x1f, 1);
        SetObjectWindow(0x1f, 1);
        *SUB_BLEND = 0;
    }
}

void LoadSenderPalette(int color)
{
    LoadSubObjPalette(GetChatPalette(Palette2, color), 0xd0, 16);
    LoadSubObjPalette(Palette2 + 16, 0xf0, 16);
    LoadSubObjPalette(GetChatPalette(Palette2, color) + 10, 0xf2, 2);
}

const u8 *GetChatPalette(const u8 *palette, int color)
{
    return palette + 256 + color * 16;
}
