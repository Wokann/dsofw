#include "nitro/mi.h"
#include "types.h"
#include "graphics_resources.h"
#include "page_icons.h"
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
#include "user_settings.h"
#include "room_wireless.h"
#include "utf16.h"

#define EDITOR_CELL &ChatCells, &CellLayouts.menuIcons

struct SenderIcons { int cells[3]; };
struct SenderIcons SenderFrameIcons = { { 19, 20, 18 } };

unsigned EditorShoulderMode;
int EditorRepeatTicks, SelectFrames;
struct ChatEditor Editor;
struct ChatCanvas EditorCanvas;

void StartVibration(int pattern, int playOnce);
void UseWidePoint(struct ChatCanvas *canvas);
void UseFinePoint(struct ChatCanvas *canvas);
void SelectEraser(struct ChatCanvas *canvas);
void SelectPen(struct ChatCanvas *canvas);
void EraseChatMessage(struct ChatCanvas *canvas);
void RecallChatMessage(struct ChatCanvas *canvas);
void SendChatMessage(struct ChatCanvas *canvas);

#define SUB_BG0 (*(volatile u16 *)0x04001008)
#define SUB_BG0_SCROLL (*(volatile u32 *)0x04001010)

static inline void ScrollEditor(int direction, int snap, int button)
{
    if (ScrollChatMessage(direction, snap)) {
        PlayUiSound(SFX_CHAT_SCROLL);
        StartVibration(0, 1);
    } else if (GetTouchState() == 1 && HitTestButtons(&ButtonLayouts.network, GetTouchX(), GetTouchY()) == button) {
        PlayUiSound(SFX_INVALID);
    }
}

static inline void FillEditorBackground(void *map)
{
    volatile u16 tile = (7 << 12) | 25;
    MIi_CpuClear16(tile, map, sizeof(EditorKeyboardMap));
}

/* The middle and right sprites follow the width of names over 50 pixels.
 * 昵称超过 50 像素时，名框中段和右端随文字宽度右移。 */
static inline int SenderFrameOffset(int part)
{
    int width = SenderName.width;
    return width <= 50 ? 0 : part * (width - 50) / 2;
}

int IsEditorExiting(void)
{
    return Editor.state == EXITING;
}

int ChatNameIndent(void)
{
    return SenderFrameOffset(2) + 55;
}

void InitEditorControls(void)
{
    volatile u32 zero = 0;
    MIi_CpuClearFast(zero, &Editor, sizeof(Editor));
    Editor.pressed = -1;
    InitChatTimer(&Editor.repeat);
    LoadSubObjPalette(Palette2, 0, Palette2_End - Palette2);
    LoadSenderPalette(GetUserTheme());
    LoadSubBgPalette(Palette1, 0, Palette1_End - Palette1);
#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    LoadSubBgPalette(&ChatBackdrop, 0, sizeof(ChatBackdrop));
#endif
    LoadSubBgPalette(KeyboardThemePalettes[GetUserTheme()], 10 * sizeof(KeyboardThemePalettes[0]),
                     sizeof(KeyboardThemePalettes[0]));
    SUB_BG0 = (SUB_BG0 & 0x43) | 4;
    LoadSubBg0Tilemap(BgMap4, 0, (unsigned long)BgMap5 - (unsigned long)BgMap4);
    SUB_BG0_SCROLL = 0;
    InitSpriteList(GetSubSpriteList());
    LoadSpriteResource(GetSubSpriteList(), &ChatCells);
    InitTextContext(ResetSubTextContext(), GetSubSpriteList()->size);
    InitLayoutText(ResetSubTextContext(), &SenderName, &TextLayouts.networkNames, 0);
    DrawMessageText(&SenderName, CopyUserName());
    InitMessageBox(ResetSubTextContext(), &NoticeButton, &TextLayouts.networkNames, 3);
    DrawMessageText(&NoticeButton, GetMessage(34));
    InitMessageBox(ResetSubTextContext(), &ProfileButton, &TextLayouts.networkNames, 3);
    InitLayoutText(ResetSubTextContext(), &KeyPreview, &TextLayouts.networkNames, 5);
    InitMemberLabels();
    PositionChatLayers();
    ClearChatCanvas(&EditorCanvas);
}

void InitChatEditor(void)
{
    InitChatCanvas(&EditorCanvas);
    InitChatTilemap();
    UploadChatCanvas(&EditorCanvas);
    InitKeyboard(22, 96, 0);
    SetGlyphDropHandler(PlaceChatGlyph, &EditorCanvas);
    LoadSubBg2Tiles(GetKeyboardTiles(), 0, GetKeyboardTileSize());
    BuildKeyboardMap(EditorKeyboardMap, 10, 0);
    LoadSubBg2Tilemap(EditorKeyboardMap, 0, sizeof(EditorKeyboardMap));
    LoadSubBg3Tiles(BgTiles1, 0, (unsigned long)AsciiTiles - (unsigned long)BgTiles1);
    FillEditorBackground(ResolveSubBg3TilemapAddress());
    LoadSubBgPalette(Palette1, 0, Palette1_End - Palette1);
#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    LoadSubBgPalette(&ChatBackdrop, 0, sizeof(ChatBackdrop));
#endif
}

void SendChatMessage(struct ChatCanvas *canvas)
{
    int lines;
    u8 *pixels = TrimChatLines((u8 *)canvas->backup, &lines, 1);
    if (CanSendChatMessage() && pixels) {
        unsigned size = lines * (256 * 16 / 2);
        AppendHistoryMessage(pixels, size, GetUserTheme(), CopyUserName());
        JumpToLatestMessage();
        QueueChatMessage(pixels, size);
        ClearChatCanvas(canvas);
        PlayUiSound(SFX_CHAT_SEND);
        StartVibration(1, 1);
    } else {
        PlayUiSound(SFX_INVALID);
    }
}

void RecallChatMessage(struct ChatCanvas *canvas)
{
    if (CopyHistoryMessage((u8 *)canvas->ink.pixels)) {
        PlayUiSound(SFX_CHAT_RECALL);
        StartVibration(1, 1);
    } else {
        PlayUiSound(SFX_INVALID);
    }
}

void EraseChatMessage(struct ChatCanvas *canvas)
{
    int lines;
    if (TrimChatLines((u8 *)canvas->backup, &lines, 1)) {
        PlayUiSound(SFX_CHAT_ERASE);
        StartVibration(3, 1);
    } else {
        PlayUiSound(SFX_INVALID);
    }
    ClearChatCanvas(canvas);
}

void SelectPen(struct ChatCanvas *canvas)
{
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    canvas->tool = 2;
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    canvas->flags = (canvas->flags & ~0x00F0) | (2 << 4);
#endif
    PlayUiSound(SFX_SELECT_PEN);
}

void SelectEraser(struct ChatCanvas *canvas)
{
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    canvas->tool = 3;
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    canvas->flags = (canvas->flags & ~0x00F0) | (3 << 4);
#endif
    PlayUiSound(SFX_SELECT_ERASER);
}

void UseFinePoint(struct ChatCanvas *canvas)
{
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    canvas->shape = 0;
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    canvas->flags = canvas->flags & ~0x000F;
#endif
    PlayUiSound(SFX_FINE_POINT);
}

void UseWidePoint(struct ChatCanvas *canvas)
{
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    canvas->shape = 1;
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    canvas->flags = (canvas->flags & ~0x000F) | 1;
#endif
    PlayUiSound(SFX_WIDE_POINT);
}

void PreviousChatMessage(void)
{
    ScrollEditor(-8, 0, 3);
}

void RepeatPreviousChatMessage(void)
{
    ScrollEditor(-8, 1, 3);
}

void NextChatMessage(void)
{
    ScrollEditor(8, 0, 4);
}

void RepeatNextChatMessage(void)
{
    ScrollEditor(8, 1, 4);
}

void HandleEditorTouch(struct ChatCanvas *canvas)
{
    int button = HitTestButtons(&ButtonLayouts.network, GetTouchX(), GetTouchY());
    u16 keys, held;

    /* Tools change on contact. Sending requires release over the same button.
     * 画笔工具在按下时切换，发送则要在原按钮上松开。 */
    if (GetTouchState() == 1) {
        switch (button) {
        case 0: case 1: case 2: case 3: case 4:
        case 9: case 10: case 11: case 12: case 13: case 14:
            Editor.pressed = button;
            break;
        case 15:
            if (GetTouchX() <= ChatNameIndent() + 23)
                Editor.pressed = button;
            break;
        }
        switch (button) {
        case 5: SelectPen(canvas); break;
        case 6: SelectEraser(canvas); break;
        case 8: UseFinePoint(canvas); break;
        case 7: UseWidePoint(canvas); break;
        case 3: PreviousChatMessage(); break;
        case 4: NextChatMessage(); break;
        case 19: SelectChatMember(); break;
        }
    } else if (RepeatDue(&Editor.repeat) && button == Editor.pressed) {
        switch (button) {
        case 3: PreviousChatMessage(); break;
        case 4: NextChatMessage(); break;
        }
        TickRepeatTimer(&Editor.repeat);
    } else if (TouchPressed() && button != Editor.pressed) {
        ResetRepeatTimer(&Editor.repeat);
    } else if (TouchPressed() && button == Editor.pressed) {
        TickRepeatTimer(&Editor.repeat);
    } else if (GetTouchState() == 3 && button == Editor.pressed) {
        switch (button) {
        case 0: SendChatMessage(canvas); break;
        case 1: RecallChatMessage(canvas); break;
        case 2: EraseChatMessage(canvas); break;
        case 9: SetChatKeyboardPage(0); break;
        case 10: SetChatKeyboardPage(1); break;
        case 11: SetChatKeyboardPage(2); break;
        case 12: SetChatKeyboardPage(3); break;
        case 13: SetChatKeyboardPage(4); break;
        case 14: Editor.state = EXITING; break;
        case 15:
            Editor.name = CopyUserName();
            Editor.message = CopyUserMessage();
            Editor.color = GetUserTheme();
            Editor.state = OPEN_PROFILE;
            break;
        }
    }
    if (GetTouchState() == 3) {
        Editor.pressed = -1;
        ResetRepeatTimer(&Editor.repeat);
    }
    keys = GetChatKeys();
    held = KeysHeld(KEY_L | KEY_R);
    if (keys & KEY_A) {
        PressKeyboardCursor();
    } else if (keys & KEY_X) {
        if (GetChatKeyboardPage() == 1)
            CycleChatKana(&EditorCanvas);
    } else if (keys & KEY_Y) {
        CycleKeyboardPage();
    } else if (held) {
        if (EditorShoulderMode == RELEASED) {
            if ((held & KEY_L) && !(held & KEY_R))
                EditorShoulderMode = L_FIRST;
            else if ((held & KEY_R) && !(held & KEY_L))
                EditorShoulderMode = R_FIRST;
        } else if (EditorShoulderMode == L_FIRST || EditorShoulderMode == L_REPEAT) {
            if (held & KEY_R) {
                EditorShoulderMode = L_REPEAT;
                EditorRepeatTicks = (EditorRepeatTicks + 1) % 10;
                if (EditorRepeatTicks == 0)
                    RepeatNextChatMessage();
            }
            if (!(held & KEY_L))
                EditorShoulderMode = RELEASED;
        } else if (EditorShoulderMode == R_FIRST || EditorShoulderMode == R_REPEAT) {
            if (held & KEY_L) {
                EditorShoulderMode = R_REPEAT;
                EditorRepeatTicks = (EditorRepeatTicks + 1) % 10;
                if (EditorRepeatTicks == 0)
                    RepeatPreviousChatMessage();
            }
            if (!(held & KEY_R))
                EditorShoulderMode = RELEASED;
        }
        if (EditorShoulderMode <= R_FIRST) {
            if (keys & KEY_L)
                NextChatMessage();
            else if (keys & KEY_R)
                PreviousChatMessage();
        }
    } else if (keys & KEY_START) {
        SendChatMessage(&EditorCanvas);
    } else if (held == 0) {
        EditorShoulderMode = RELEASED;
        EditorRepeatTicks = 0;
    }
    /* A short Select recalls a message. Holding it clears the canvas once.
     * 短按 Select 取回消息，长按达到阈值时只清空一次。 */
    if (KeysPressed(KEY_SELECT)) {
        SelectFrames = 0;
    } else if (KeysHeld(KEY_SELECT)) {
        if (SelectFrames < 30) {
            SelectFrames++;
            if (SelectFrames == 30)
                EraseChatMessage(&EditorCanvas);
        }
    } else if (KeysReleased(KEY_SELECT)) {
        if (SelectFrames < 30)
            RecallChatMessage(&EditorCanvas);
    }
}

void DrawSenderName(void)
{
    struct SenderIcons parts = SenderFrameIcons;
    int i;
    SenderName.palette = 6;
    DrawMessageSprites(&SenderName, 0, 0, 0, 0);
    for (i = 0; i < sizeof(parts.cells) / sizeof(*parts.cells); i++) {
        int x = SenderFrameOffset(i);
        DrawCellPalette(GetSubSpriteList(), EDITOR_CELL, parts.cells[i], x, 0, GetChatButtonPalette(15, 1));
    }
}
