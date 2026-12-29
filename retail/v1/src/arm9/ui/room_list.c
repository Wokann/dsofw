#include "nitro/mi.h"
#include "graphics_resources.h"
#include "ui_sound.h"
#include "pictochat.h"
#include "button_layouts.h"
#include "cell_layouts.h"
#include "dialog.h"
#include "graphics_load.h"
#include "input.h"
#include "message_box.h"
#include "messages.h"
#include "room_labels.h"
#include "text_layouts.h"
#include "ui_controls.h"
#include "ui_flags.h"
#include "user_settings.h"
#include "room_wireless.h"
#include "utf16.h"

struct RoomRow {
    struct MessageBox name, count;
    int button, frame, icon;
};

struct RoomCursor {
    int target, position;
};

/* The menu reset also clears cursor motion and touch input.
 * 重置菜单时一并清除光标动画和触摸状态。 */
struct RoomMenu {
    int frame, titleY;
    int confirmed, selection;
    int timer, scanIndex;
    int dialog;
    struct RoomCursor cursor;
    struct TouchButtons buttons;
};

unsigned short RoomFadeIn(int frame, int duration);
unsigned short RoomFadeOut(int frame, int duration);
void DrawRoomList(void);
int RequestPowerOff(void);

extern u16 PlayerCountSuffix[], EmptyPlayerCount[];

int GetRoomIconIndex(int value);

enum RoomDialog {
    ROOM_LIST, POWER_PROMPT, ROOM_NOTICE, POWER_NOTICE, NAMED_NOTICE, RETURN_PROMPT, EXIT_PROMPT
};

void StartChatBufferProcessor(void);
void SetAlphaBlend(volatile u32 *control, unsigned first, unsigned second, unsigned eva, unsigned evb);

#define MAIN_DISPLAY (*(volatile u32 *)0x04000000)
#define SUB_DISPLAY (*(volatile u32 *)0x04001000)
#define MAIN_BLEND ((volatile u32 *)0x04000050)
#define SUB_BLEND ((volatile u32 *)0x04001050)

enum {
    BG0 = 1, BG1 = 2, BG2 = 4, BG3 = 8, OBJ = 16,
    ALL_BG = BG0 | BG1 | BG2 | BG3, UPPER_BG = BG1 | BG2 | BG3,
    HALF = 8, FRAMES = 16
};

int RoomRepeatTicks;
unsigned RoomShoulderMode;
int RoomLayerFrame;
struct MessageBox RoomTitle;
struct RoomMenu RoomMenu;
struct RoomRow RoomRows[4];

void ClearRoomCursor(struct RoomCursor *cursor);

void UpdateRoomPanel(void);
void HandleRoomDialog(void);
void ShowRoomChoices(void);
void ShowRoomPowerChoices(void);
void ShowRoomReturnChoices(void);
void HandleRoomInput(void);
void CheckRoomNotice(void);
void UpdateRoomCounts(void);
void UpdateRoomCursor(struct RoomCursor *cursor);
void SetRoomCursor(struct RoomCursor *cursor, int row);

static inline void SetRoomLayers(u32 main, u32 sub)
{
    MAIN_DISPLAY = (MAIN_DISPLAY & ~(31u << 8)) | main << 8;
    SUB_DISPLAY = (SUB_DISPLAY & ~(31u << 8)) | sub << 8;
}

void InitRoomList(void)
{
    LoadSubObjPalette(Palette4, 0, (u32)Palette5 - (u32)Palette4);
    LoadSubObjPalette(Palette6 + USER_SETTINGS->profile.theme * 32, 0x1e0, 32);
    ResetDialogPanel();
    InitDialogChoices(0x21, 0x2a, 6);
    SetUiFlag0();
    InitSpriteList(GetSubSpriteList());
    LoadSpriteResource(GetSubSpriteList(), &MenuCells);
    InitTextContext(ResetSubTextContext(), GetSubSpriteList()->size);
    InitDialogChoiceText(ResetSubTextContext());
    InitDialogText(ResetSubTextContext());
    InitMessageBox(ResetSubTextContext(), &RoomTitle, &TextLayouts.rooms, 15);

    struct RoomValues names = RoomLabelEntries;
    struct RoomValues counts = PlayerCountEntries;
    struct RoomValues buttons = RoomIndices;
    struct RoomValues frames = RoomLabelIndices;
    int i;

    MI_CpuFill8(RoomRows, 0, sizeof(RoomRows));
    for (i = 0; i < 4; i++) {
        InitMessageBox(ResetSubTextContext(), &RoomRows[i].name, &TextLayouts.rooms, names.row[i]);
        InitLayoutText(ResetSubTextContext(), &RoomRows[i].count, &TextLayouts.rooms, counts.row[i]);
        DrawMessageText(&RoomRows[i].count, EmptyPlayerCount);
        RoomRows[i].button = buttons.row[i];
        RoomRows[i].frame = frames.row[i];
        RoomRows[i].icon = 0;
    }

    MI_CpuFill8(&RoomMenu, 0, sizeof(RoomMenu));
    ResetTouchButtons(&RoomMenu.buttons);
    ClearRoomCursor(&RoomMenu.cursor);
    RoomMenu.dialog = ROOM_LIST;
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    UpdateChatHistory();
#endif
}

void PromptRoomReturn(void)
{
    RoomMenu.dialog = RETURN_PROMPT;
    CloseDialog();
}

int FadeRoomListIn(void)
{
    int y = (++RoomMenu.frame + 6) * 3 / 2 - 24;
    if (y > 0)
        y = 0;
    RoomMenu.titleY = y;
    /* The background layers change before the room sprites fade in.
     * 先切换背景图层，再淡入房间列表的精灵。 */
    if (RoomLayerFrame < FRAMES) {
        if (++RoomLayerFrame < HALF) {
            SetRoomLayers(ALL_BG, BG0 | BG3);
            unsigned evb = RoomFadeOut(RoomLayerFrame, HALF);
            SetAlphaBlend(MAIN_BLEND, UPPER_BG, BG0, RoomFadeIn(RoomLayerFrame, HALF), evb);
            evb = RoomFadeOut(RoomLayerFrame, HALF);
            SetAlphaBlend(SUB_BLEND, BG3, BG0, RoomFadeIn(RoomLayerFrame, HALF), evb);
        } else {
            int frame = RoomLayerFrame - HALF;
            SetRoomLayers(ALL_BG | OBJ, BG0 | BG3 | OBJ);
            unsigned evb = RoomFadeOut(frame, HALF);
            SetAlphaBlend(MAIN_BLEND, OBJ, UPPER_BG, RoomFadeIn(frame, HALF), evb);
            evb = RoomFadeOut(frame, HALF);
            SetAlphaBlend(SUB_BLEND, OBJ, BG3, RoomFadeIn(frame, HALF), evb);
        }
        if (RoomLayerFrame == FRAMES)
            StartChatBufferProcessor();
    } else {
        SetRoomLayers(ALL_BG | OBJ, BG3 | OBJ);
        unsigned evb = RoomFadeOut(RoomMenu.frame, FRAMES);
        SetAlphaBlend(SUB_BLEND, OBJ, ALL_BG, RoomFadeIn(RoomMenu.frame, FRAMES), evb);
    }
    UpdateRoomPanel();
    DrawRoomList();
    return RoomLayerFrame == FRAMES && RoomMenu.frame == FRAMES;
}

int FadeRoomListOut(void)
{
    if (RoomMenu.frame < FRAMES)
        RoomMenu.frame++;
    unsigned evb = RoomFadeIn(RoomMenu.frame, FRAMES);
    SetAlphaBlend(SUB_BLEND, OBJ, ALL_BG, RoomFadeOut(RoomMenu.frame, FRAMES), evb);
    UpdateRoomPanel();
    DrawRoomList();
    return RoomMenu.frame == FRAMES;
}

int UpdateRoomList(void)
{
    CheckRoomNotice();
    UpdateRoomCounts();
    HandleRoomDialog();
    UpdateRoomPanel();
    DrawRoomList();
    if (RoomMenu.dialog == ROOM_LIST)
        UpdateTouchButtons(&RoomMenu.buttons, &ButtonLayouts.network13);
    UpdateRoomCursor(&RoomMenu.cursor);
    if (RoomMenu.confirmed && GetRoomNetworkState() >= ROOM_READY) {
        PlayUiSound(SFX_CONFIRM);
        *GetRoomSelection() = RoomMenu.selection;
    #if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
        FinishRoomScan();
    #endif
        BeginRoomConnection(RoomMenu.selection, 0);
        RoomMenu.frame = 0;
        return 2;
    }
    return 0;
}

void ClearRoomCursor(struct RoomCursor *cursor)
{
    MI_CpuFill8(cursor, 0, sizeof(*cursor));
}

void SetRoomCursor(struct RoomCursor *cursor, int row)
{
    cursor->target = row * (32 << 12);
    PlayUiSound(SFX_FOCUS);
}

void UpdateRoomCursor(struct RoomCursor *cursor)
{
    /* 12 fractional bits, one fifth of the remaining distance per step.
     * 坐标保留 12 位小数，每步移动剩余距离的五分之一。 */
    cursor->position = (cursor->position * 8 + cursor->target * 2) / 10;
}

int GetRoomCursorY(struct RoomCursor *cursor)
{
    return cursor->position >> 12;
}

void UpdateRoomCounts(void)
{
    int i;
    u16 text[8];

#if FW_REGION == INTL && FW_INTL_VERSION < 3
    if (GetRoomNetworkState() != ROOM_READY || ++RoomMenu.timer != 200)
        return;
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    if (GetRoomNetworkState() != ROOM_READY)
        return;
    RoomMenu.timer++;
#endif

    /* Poll one room at a time, then refresh the counts for all four.
     * 每次轮询一个房间，随后刷新四行人数。 */
    RoomMenu.timer = 0;
    RequestRoomScan(RoomMenu.scanIndex, 0, 0, 1000);
    RoomMenu.scanIndex++;
    RoomMenu.scanIndex %= 4;
    for (i = 0; i < 4; i++) {
        struct RoomInfo *info = FindRoomInfo(i);
        if (info) {
            RoomRows[i].icon = GetRoomIconIndex(GetRoomIconLevel(info)) + 8;
            WriteDecimal(text, GetRoomPlayerCount(info));
            Utf16StrCat(text, PlayerCountSuffix);
            DrawMessageText(&RoomRows[i].count, text);
        } else {
            RoomRows[i].icon = 0;
            Utf16StrCpy(text, EmptyPlayerCount);
            DrawMessageText(&RoomRows[i].count, text);
        }
    }
}

void CheckRoomNotice(void)
{
    u16 text[128];

    if (RoomMenu.dialog == ROOM_NOTICE)
        return;
    if (RoomMenu.dialog == NAMED_NOTICE)
        return;
    if (RoomMenu.dialog == POWER_NOTICE)
        return;
    switch (GetRoomNetworkState()) {
    case ROOM_ERROR:
        RoomMenu.dialog = ROOM_NOTICE;
        ShowDialog(0x3b, 1);
        SetDialogChoiceText(0x22, 0);
        HideSecondChoice();
        break;
    case ROOM_REJECTED:
        RoomMenu.dialog = NAMED_NOTICE;
        FormatRoomNotice(text, *GetRoomSelection());
        ShowDialogText(0x3c, 1, text);
        SetDialogChoiceText(0x22, 0);
        HideSecondChoice();
        break;
    case ROOM_FAILED:
        RoomMenu.dialog = POWER_NOTICE;
        ShowDialog(0x3d, 1);
        SetDialogChoiceText(0x22, 0);
        HideSecondChoice();
        break;
    }
}

void HandleRoomInput(void)
{
    u16 keys = GetChatKeys();
    u16 held = KeysHeld(KEY_L | KEY_R);
    int i;

    /* The first shoulder held sets the direction when both are down.
     * 同时按住两个肩键时，以先按下的键决定方向。 */
    if (keys & KEY_UP) {
        if (RoomMenu.selection > 0)
            SetRoomCursor(&RoomMenu.cursor, --RoomMenu.selection);
    } else if (keys & KEY_DOWN) {
        if (RoomMenu.selection < 3)
            SetRoomCursor(&RoomMenu.cursor, ++RoomMenu.selection);
    } else if (held) {
        if (RoomShoulderMode == RELEASED) {
            if ((held & KEY_L) && !(held & KEY_R))
                RoomShoulderMode = L_FIRST;
            else if ((held & KEY_R) && !(held & KEY_L))
                RoomShoulderMode = R_FIRST;
        } else if (RoomShoulderMode == L_FIRST || RoomShoulderMode == L_REPEAT) {
            if (held & KEY_R) {
                RoomShoulderMode = L_REPEAT;
                RoomRepeatTicks = (RoomRepeatTicks + 1) % 10;
                if (RoomRepeatTicks == 0)
                    RepeatNextChatMessage();
            }
            if (!(held & KEY_L))
                RoomShoulderMode = RELEASED;
        } else if (RoomShoulderMode == R_FIRST || RoomShoulderMode == R_REPEAT) {
            if (held & KEY_L) {
                RoomShoulderMode = R_REPEAT;
                RoomRepeatTicks = (RoomRepeatTicks + 1) % 10;
                if (RoomRepeatTicks == 0)
                    RepeatPreviousChatMessage();
            }
            if (!(held & KEY_R))
                RoomShoulderMode = RELEASED;
        }
        if (RoomShoulderMode <= R_FIRST) {
            if (keys & KEY_L)
                NextChatMessage();
            else if (keys & KEY_R)
                PreviousChatMessage();
        }
    } else if (held == 0) {
        RoomShoulderMode = RELEASED;
        RoomRepeatTicks = 0;
    }

    for (i = 0; i < 4; i++) {
        if (CheckButtonRelease(&RoomMenu.buttons, RoomRows[i].button)) {
            RoomMenu.confirmed = 1;
            RoomMenu.selection = i;
        }
    }
    if (DialogChoiceSelected(0)) {
        RoomMenu.confirmed = 1;
    } else if (DialogChoiceSelected(1)) {
        PlayUiSound(SFX_SELECT);
        RoomMenu.dialog = POWER_PROMPT;
        ShowDialog(0x48, 1);
        SetDialogChoiceText(0x25, 0);
        SetDialogChoiceText(0x27, 1);
    }
}

void ShowRoomReturnChoices(void)
{
    SetDialogChoiceText(0x25, 0);
    SetDialogChoiceText(0x29, 1);
    ShowFirstChoice();
    ShowSecondChoice();
}

void ShowRoomPowerChoices(void)
{
    SetDialogChoiceText(0x25, 0);
    SetDialogChoiceText(0x27, 1);
    ShowFirstChoice();
    ShowSecondChoice();
}

void ShowRoomChoices(void)
{
    SetDialogChoiceText(0x21, 0);
    SetDialogChoiceText(0x2a, 1);
    ShowFirstChoice();
    ShowSecondChoice();
}

void HandleRoomDialog(void)
{
    switch (RoomMenu.dialog) {
    case ROOM_LIST:
        HandleRoomInput();
        break;
    case POWER_PROMPT:
        if (DialogChoiceSelected(0)) {
            RequestPowerOff();
        } else if (DialogChoiceSelected(1)) {
            PlayUiSound(SFX_CANCEL);
            RoomMenu.dialog = ROOM_LIST;
            CloseDialog();
            ShowRoomChoices();
        }
        break;
    case ROOM_NOTICE:
    case NAMED_NOTICE:
        if (DialogChoiceSelected(0)) {
            PlayUiSound(SFX_SELECT);
            RoomMenu.dialog = ROOM_LIST;
            CloseDialog();
            ShowRoomChoices();
        #if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
            DisconnectRoom();
        #endif
        }
        break;
    case POWER_NOTICE:
        if (DialogChoiceSelected(0))
            RequestPowerOff();
        break;
    case RETURN_PROMPT:
        if (!DialogActive()) {
            ShowDialog(0x46, 1);
            ShowRoomReturnChoices();
        }
        if (DialogChoiceSelected(0)) {
            ResumeRoomWireless();
            RoomMenu.dialog = ROOM_LIST;
            CloseDialog();
            PlayUiSound(SFX_SELECT);
            ShowRoomChoices();
            PlayUiSound(SFX_SELECT);
        } else if (DialogChoiceSelected(1)) {
            RoomMenu.dialog = EXIT_PROMPT;
            CloseDialog();
            HideFirstChoice();
            HideSecondChoice();
            PlayUiSound(SFX_SELECT);
        }
        break;
    case EXIT_PROMPT:
        if (!DialogActive()) {
            ShowDialog(0x48, 1);
            ShowRoomPowerChoices();
        }
        if (DialogChoiceSelected(0)) {
            PlayUiSound(SFX_CONFIRM);
            RequestPowerOff();
        } else if (DialogChoiceSelected(1)) {
            RoomMenu.dialog = RETURN_PROMPT;
            CloseDialog();
            HideFirstChoice();
            HideSecondChoice();
            PlayUiSound(SFX_SELECT);
        }
        break;
    }
}

void UpdateRoomPanel(void)
{
    UpdateDialogChoices();
    UpdateDialogPanel();
}

void DrawRoomList(void)
{
    struct RoomRow *rows = RoomRows;
    int i;

    DrawChatHistory();
    DrawMessageSprites(&RoomTitle, 0, RoomMenu.titleY, 0, 0);
    DrawDialogChoices();
    DrawDialogPanel();
    DrawCell(GetSubSpriteList(), &MenuCells, &CellLayouts.network,
             12, 0, GetRoomCursorY(&RoomMenu.cursor));
    for (i = 0; i < 4; i++) {
        struct RoomRow *row = &rows[i];
        int palette;

        /* The row frame and background share the button palette.
         * 每行的边框和背景共用按钮状态决定的调色板。 */
        switch (GetButtonState(&RoomMenu.buttons, row->button)) {
        case -1: palette = 2; break;
        case 1: palette = 3; break;
        case 2: palette = 4; break;
        default: palette = 2; break;
        }
        DrawMessageSprites(&RoomRows[i].name, 0, 0, 0, 0);
        if (row->icon)
            DrawCell(GetSubSpriteList(), &MenuCells, &CellLayouts.network,
                     row->icon, 0, i * 32);
        DrawMessageSprites(&row->count, 0, 0, 0, 0);
        DrawFixedCellPalette(GetSubSpriteList(), &MenuCells, &CellLayouts.network,
                             row->frame, palette);
        DrawCellPalette(GetSubSpriteList(), &MenuCells, &CellLayouts.network,
                        0, 0, i * 32, palette);
    }
    UpdateChatHistory();
}
