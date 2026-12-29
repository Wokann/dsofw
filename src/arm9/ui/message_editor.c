#include "system_language.h"
#include "sprite.h"
#include "ui_sound.h"
#include "profile_editor.h"

#define CELLS &MenuCells, &CellLayouts.messageEditor

#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    struct TabOffsets { int values[3]; };
    struct TabOffsets MessageTabOffsets = { { 16, 16, -32 } };
#endif

static int MessageFirstTile, MessageFrame;
static struct TouchButtons MessageButtons;
static struct MessageBox MessageCancelLabel, MessageSaveLabel;
static struct MessageBox MessageSlots[26];
static u16 MessageKeyboardMap[32][32];

static u16 MessageFadeOut(int frame, int duration);
static u16 MessageFadeIn(int frame, int duration);
static int MessageCancelPressed(void);
static int MessageSavePressed(void);
static void MessageUpdateSlots(void);
static void MessageInitLabels(void);
static void MessageDrawEditor(int y);

void InitMessageEditor(void)
{
    BuildKeyboardMap(MessageKeyboardMap, 10, MessageFirstTile);
    InitKeyboard(40, 56, 1);
    SUB_BG3_SCROLL = KEYBOARD_SCROLL(-56);
    InitKeyboardLayers(MessageKeyboardMap);
    LoadSubBg3Tiles(GetKeyboardTiles(), MessageFirstTile * 32, GetKeyboardTileSize());
    MessageInitLabels();
    MessageFrame = 0;
    SetDialogChoiceText(32, 0);
    SetDialogChoiceText(40, 1);
}

int UpdateMessageEditor(void)
{
    int next = 0;

    SUB_BG3_SCROLL = KEYBOARD_SCROLL(-56);
    LoadSubBg3Tiles(GetKeyboardTiles(), MessageFirstTile * 32, GetKeyboardTileSize());
    UpdateTouchButtons(&MessageButtons, &ButtonLayouts.messageEditor);
    ReadProfileKeyboard();

    if (MessageSavePressed()) {
        BOOT_SHARED->settingsInvalid = 0;

    #if FW_REGION == INTL && FW_INTL_VERSION < 3
        MIi_CpuCopy16(GetProfileInputText(), USER_SETTINGS->profile.message.text,
                  sizeof(USER_SETTINGS->profile.message.text));
    #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
        volatile u16 blank = 0;
        MIi_CpuClear16(blank, USER_SETTINGS->profile.message.text, sizeof(USER_SETTINGS->profile.message.text));
        unsigned bytes = GetProfileInputLength() * sizeof(u16);
        MIi_CpuCopy16(GetProfileInputText(), USER_SETTINGS->profile.message.text, bytes);
    #endif

        USER_SETTINGS->profile.message.length = GetProfileInputLength();
        SaveUserSettings(USER_SETTINGS);
        ShowDialog(80, 0);
        PlayUiSound(SFX_CONFIRM);
        HideFirstChoice();
        HideSecondChoice();
        next = 1;
    } else if (MessageCancelPressed()) {
        PlayUiSound(SFX_CANCEL);
        next = 1;
    }

    SelectProfilePage(&MessageButtons);
    MessageUpdateSlots();
    MessageDrawEditor(0);
    if (next)
        DisableChoiceInput();
    return next;
}

int ShowMessageEditor(void)
{
    unsigned evb;
    if (MessageFrame < FRAMES)
        MessageFrame++;
    evb = MessageFadeOut(MessageFrame, FRAMES);
    SetAlphaBlend(SUB_BLEND, BG3, BG0, MessageFadeIn(MessageFrame, FRAMES), evb);
    ShowProfileLayers(BG0 | BG3 | OBJ);
    SUB_BG3_SCROLL = KEYBOARD_SCROLL(MessageFrame - 73);
    /* The message panel leads the name panel by one pixel.
     * 留言面板入场时比昵称面板向上偏移一个像素。 */
    MessageDrawEditor(-(MessageFrame - 15));
    EnableChoiceInput();
    if (MessageFrame == FRAMES) {
        MessageFrame = 0;
        return 1;
    }
    return 0;
}

int HideMessageEditor(void)
{
    unsigned evb;
    if (!DialogActive() && MessageFrame < FRAMES)
        MessageFrame++;
    evb = MessageFadeIn(MessageFrame, FRAMES);
    SetAlphaBlend(SUB_BLEND, BG3, BG0, MessageFadeOut(MessageFrame, FRAMES), evb);
    SUB_BG3_SCROLL = KEYBOARD_SCROLL(-56 - MessageFrame);
    MessageDrawEditor(MessageFrame);
    if (MessageFrame == FRAMES) {
        MessageFrame = 0;
        ShowProfileLayers(BG0 | OBJ);
        return 1;
    }
    return 0;
}

static void MessageDrawEditor(int y)
{
    struct SpriteList *list = GetSubSpriteList();
    struct KeyCorner corners[4];
    int i, palette;

    GetKeyCorners(corners);
    DrawCellModePriority(GetSubSpriteList(), CELLS, 29, corners[0].x, corners[0].y + y, 1, 0);
    DrawCellModePriority(GetSubSpriteList(), CELLS, 30, corners[1].x, corners[1].y + y, 1, 0);
    DrawCellModePriority(GetSubSpriteList(), CELLS, 31, corners[2].x, corners[2].y + y, 1, 0);
    DrawCellModePriority(GetSubSpriteList(), CELLS, 32, corners[3].x, corners[3].y + y, 1, 0);
    if (GetChatKeyboardPage() == 0)
        DrawCellModePriority(GetSubSpriteList(), CELLS, 40, 0, y, 1, 0);
    else
        DrawCellModePriority(GetSubSpriteList(), CELLS, 41, 0, y, 1, 0);
    /* Two lines of 13 characters. / 留言分两行，每行 13 格。 */
    for (i = 0; i < 26; i++)
        DrawMessageSprites(&MessageSlots[i], i % 13 * 16, y + i / 13 * 16, 0, 1);
    DrawMessageSprites(&MessageSaveLabel, 0, y, 0, 1);
    palette = GetButtonState(&MessageButtons, SAVE) == 1 ? 15 : 10;
    DrawCellPaletteMode(list, CELLS, 39, 0, y, palette, 1);
    DrawMessageSprites(&MessageCancelLabel, 0, y, 0, 1);
    palette = GetButtonState(&MessageButtons, CANCEL) == 1 ? 15 : 10;
    DrawCellPaletteMode(list, CELLS, 38, 0, y, palette, 1);

    /* Japanese moves the kana tab above the two Latin tabs.
     * 日文界面把假名页移到两种拉丁字母页之前。 */
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    int japanese[3] = { 16, 16, -32 };
    int other[3];
    int *offsets;
    ZeroBytes(other, sizeof(other));
    offsets = SYSTEM_LANGUAGE == JAPANESE ? japanese : other;
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    struct TabOffsets japanese = MessageTabOffsets;
    int other[3];
    int *offsets;
    ZeroBytes(other, sizeof(other));
    offsets = SYSTEM_LANGUAGE == JAPANESE ? japanese.values : other;
#endif

    palette = GetChatKeyboardPage() == 0 ? 15 : 2;
    DrawCellPaletteMode(list, CELLS, 33, 0, offsets[0] + y, palette, 1);
    palette = GetChatKeyboardPage() == 2 ? 15 : 2;
    DrawCellPaletteMode(list, CELLS, 34, 0, offsets[1] + y, palette, 1);
    palette = GetChatKeyboardPage() == 1 ? 15 : 2;
    DrawCellPaletteMode(list, CELLS, 35, 0, offsets[2] + y, palette, 1);
    palette = GetChatKeyboardPage() == 3 ? 15 : 2;
    DrawCellPaletteMode(list, CELLS, 36, 0, y, palette, 1);
    palette = GetChatKeyboardPage() == 4 ? 15 : 2;
    DrawCellPaletteMode(list, CELLS, 37, 0, y, palette, 1);
    DrawBlendedCell(list, CELLS, 26, 0, y, 1);
    DrawBlendedCell(list, CELLS, 27, 0, y, 1);
    for (i = 0; i < 26; i++) {
        int cell = IsProfileCursorAt(i) ? 28 : i;
        int x, dy;
        if (cell == 28) {
            dy = i / 13 * 16;
            x = i % 13 * 16;
        } else {
            x = dy = 0;
        }
        DrawBlendedCell(list, CELLS, cell, x, dy + y, 1);
    }
}

static void MessageInitLabels(void)
{
    int i;
    u16 text[2];
    BeginMessageInput();
    for (i = 0; i < 26; i++) {
        struct MessageBox *slot = &MessageSlots[i];
        InitLayoutText(ResetSubTextContext(), slot, &TextLayouts.messageEditor, 0);
        text[0] = ' ';
        text[1] = 0;
        DrawMessageText(slot, text);
    }
    InitMessageBox(ResetSubTextContext(), &MessageSaveLabel, &TextLayouts.messageEditor, 18);
    InitMessageBox(ResetSubTextContext(), &MessageCancelLabel, &TextLayouts.messageEditor, 17);
    InitChatKeys(KEY_A | KEY_B | KEY_RIGHT | KEY_LEFT | KEY_UP | KEY_DOWN | KEY_R | KEY_L);
    ResetTouchButtons(&MessageButtons);
    LoadKeyboardPalette();
}

static void MessageUpdateSlots(void)
{
    int i;
    u16 text[2];
    for (i = 0; i < 26; i++) {
        if (i < GetProfileInputLength()) {
            text[0] = GetProfileInputText()[i];
            text[1] = 0;
            DrawMessageText(&MessageSlots[i], text);
        } else {
            text[0] = ' ';
            text[1] = 0;
            DrawMessageText(&MessageSlots[i], text);
        }
    }
}

static int MessageSavePressed(void)
{
    struct KeyCorner corners[4];
    GetKeyCorners(corners);
    if (CheckButtonRelease(&MessageButtons, SAVE) ||
        ((GetChatKeys() & KEY_A) && corners[0].x == 144 && corners[0].y == 145)) {
        return 1;
    }
    return 0;
}

static int MessageCancelPressed(void)
{
    struct KeyCorner corners[4];
    GetKeyCorners(corners);
    if (CheckButtonRelease(&MessageButtons, CANCEL))
        return 1;
    if ((GetChatKeys() & KEY_A) && corners[0].x == 44 && corners[0].y == 145)
        return 1;
    return 0;
}

static u16 MessageFadeIn(int frame, int duration)
{
    return (frame << 4) / duration;
}

static u16 MessageFadeOut(int frame, int duration)
{
    return ((duration - frame) << 4) / duration;
}
