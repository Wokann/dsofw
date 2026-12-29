#include "system_language.h"
#include "sprite.h"
#include "ui_sound.h"
#include "profile_editor.h"

#define CELLS &MenuCells, &CellLayouts.nameEditor

#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    struct TabOffsets { int values[3]; };
    struct TabOffsets NameTabOffsets = { { 16, 16, -32 } };
#endif

static int NameFirstTile, NameFrame;
static struct TouchButtons NameButtons;
static struct MessageBox NameCancelLabel, NameSaveLabel;
static struct MessageBox NameSlots[10];
static u16 NameKeyboardMap[32][32];

static int NameCancelPressed(void);
static int NameSavePressed(void);
static u16 NameFadeOut(int frame, int duration);
static u16 NameFadeIn(int frame, int duration);
static void NameDrawEditor(int y);
static void NameUpdateSlots(void);
static void NameInitLabels(void);
static int NextNameScreen(void);

void InitNameEditor(void)
{
    struct FrameState *state = GetFrameState();
    BuildKeyboardMap(NameKeyboardMap, 10, NameFirstTile);
    InitKeyboard(40, 56, 1);
    InitKeyboardLayers(NameKeyboardMap);
    LoadSubBg3Tiles(GetKeyboardTiles(), NameFirstTile * 32, GetKeyboardTileSize());
    if (GetFrameState()->allowShortcut)
        SetStepTransitionTarget(STEP_NAME);
    NameInitLabels();
    if (state->allowShortcut) {
        ShowFirstChoice();
        ShowSecondChoice();
    }
    NameFrame = 0;
    SetDialogChoiceText(32, 0);
    SetDialogChoiceText(40, 1);
}

int UpdateNameEditor(void)
{
    int next = 0;

    LoadSubBg3Tiles(GetKeyboardTiles(), NameFirstTile * 32, GetKeyboardTileSize());
    UpdateTouchButtons(&NameButtons, &ButtonLayouts.nameEditor);
    ReadProfileKeyboard();

    if (NameSavePressed()) {
        BOOT_SHARED->settingsInvalid = 0;

    #if FW_REGION == INTL && FW_INTL_VERSION < 3
        MIi_CpuCopy16(GetProfileInputText(), USER_SETTINGS->profile.name.text,
                  sizeof(USER_SETTINGS->profile.name.text));
    #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
        volatile u16 blank = 0;
        MIi_CpuClear16(blank, USER_SETTINGS->profile.name.text, sizeof(USER_SETTINGS->profile.name.text));
        unsigned bytes = GetProfileInputLength() * sizeof(u16);
        MIi_CpuCopy16(GetProfileInputText(), USER_SETTINGS->profile.name.text, bytes);
    #endif

        USER_SETTINGS->profile.name.length = GetProfileInputLength();
        SaveUserSettings(USER_SETTINGS);
    #if FW_REGION == IQUE || FW_REGION == KOR
        GetFrameState()->namePreviewDrawn = 0;
    #endif
        if (GetFrameState()->allowShortcut)
            StartStepAnimationBefore(STEP_DATE);
        if (GetFrameState()->allowShortcut)
            StartStepAnimationBefore(STEP_NAME);
        else
            RefreshUserName();
        ShowDialog(88, 0);
        HideFirstChoice();
        HideSecondChoice();
        next = NextNameScreen();
    } else if (NameCancelPressed()) {
        if (GetFrameState()->allowShortcut) {
            PlayUiSound(SFX_INVALID);
        } else {
            PlayUiSound(SFX_CANCEL);
            next = NextNameScreen();
        }
    }

    SelectProfilePage(&NameButtons);
    NameUpdateSlots();
    NameDrawEditor(0);
    if (next)
        DisableChoiceInput();
    return next;
}

int ShowNameEditor(void)
{
    unsigned evb;
    if (NameFrame < FRAMES)
        NameFrame++;
    ShowProfileLayers(BG0 | BG3 | OBJ);
    evb = NameFadeOut(NameFrame, FRAMES);
    SetAlphaBlend(SUB_BLEND, BG3, BG0, NameFadeIn(NameFrame, FRAMES), evb);
    SUB_BG3_SCROLL = KEYBOARD_SCROLL(NameFrame - 72);
    NameDrawEditor(-(NameFrame - 16));
    EnableChoiceInput();
    if (NameFrame == FRAMES) {
        NameFrame = 0;
        return 1;
    }
    return 0;
}

int HideNameEditor(void)
{
    unsigned evb;
    if (!DialogActive() && NameFrame < FRAMES)
        NameFrame++;
    evb = NameFadeIn(NameFrame, FRAMES);
    SetAlphaBlend(SUB_BLEND, BG3, BG0, NameFadeOut(NameFrame, FRAMES), evb);
    SUB_BG3_SCROLL = KEYBOARD_SCROLL(-56 - NameFrame);
    NameDrawEditor(NameFrame);
    if (NameFrame == FRAMES) {
        NameFrame = 0;
        ShowProfileLayers(BG0 | OBJ);
        SUB_BG3_SCROLL = 0;
        return 1;
    }
    return 0;
}

static int NextNameScreen(void)
{
    return GetFrameState()->allowShortcut ? 5 : 1;
}

static void NameInitLabels(void)
{
    int i;
    u16 text[2];
    BeginNameInput();
    for (i = 0; i < 10; i++) {
        struct MessageBox *slot = &NameSlots[i];
        InitLayoutText(ResetSubTextContext(), slot, &TextLayouts.nameEditor, 0);
        text[0] = ' ';
        text[1] = 0;
        DrawMessageText(slot, text);
    }
    InitMessageBox(ResetSubTextContext(), &NameSaveLabel, &TextLayouts.nameEditor, 161);
    InitMessageBox(ResetSubTextContext(), &NameCancelLabel, &TextLayouts.nameEditor, 160);
    InitChatKeys(KEY_A | KEY_B | KEY_RIGHT | KEY_LEFT | KEY_UP | KEY_DOWN | KEY_R | KEY_L);
    ResetTouchButtons(&NameButtons);
    LoadKeyboardPalette();
}

static void NameUpdateSlots(void)
{
    int i;
    u16 text[2];
    for (i = 0; i < 10; i++) {
        if (i < GetProfileInputLength()) {
            text[0] = GetProfileInputText()[i];
            text[1] = 0;
            DrawMessageText(&NameSlots[i], text);
        } else {
            text[0] = ' ';
            text[1] = 0;
            DrawMessageText(&NameSlots[i], text);
        }
    }
}

static void NameDrawEditor(int y)
{
    struct KeyCorner corners[4];
    int i;
    struct SpriteList *list;
    int palette;

    list = GetSubSpriteList();
    GetKeyCorners(corners);
    DrawCellModePriority(GetSubSpriteList(), CELLS, 16, corners[0].x, corners[0].y + y, 1, 0);
    DrawCellModePriority(GetSubSpriteList(), CELLS, 17, corners[1].x, corners[1].y + y, 1, 0);
    DrawCellModePriority(GetSubSpriteList(), CELLS, 18, corners[2].x, corners[2].y + y, 1, 0);
    DrawCellModePriority(GetSubSpriteList(), CELLS, 19, corners[3].x, corners[3].y + y, 1, 0);
    if (GetChatKeyboardPage() == 0)
        DrawCellModePriority(GetSubSpriteList(), CELLS, 24, 0, y, 1, 0);
    else
        DrawCellModePriority(GetSubSpriteList(), CELLS, 25, 0, y, 1, 0);
    for (i = 0; i < 10; i++)
        DrawMessageSprites(&NameSlots[i], i * 16, y, 0, 1);
    if (HasProfileText())
        DrawMessageSprites(&NameSaveLabel, 0, y, 0, 1);
    if (!GetFrameState()->allowShortcut)
        DrawMessageSprites(&NameCancelLabel, 0, y, 0, 1);
    if (!HasProfileText())
        palette = 10;
    else
        palette = GetButtonState(&NameButtons, SAVE) == 1 ? 15 : 10;
    DrawCellPaletteMode(list, CELLS, 23, 0, y, palette, 1);
    if (GetFrameState()->allowShortcut)
        palette = 10;
    else
        palette = GetButtonState(&NameButtons, CANCEL) == 1 ? 15 : 10;
    DrawCellPaletteMode(list, CELLS, 22, 0, y, palette, 1);

    /* Japanese moves the kana tab above the two Latin tabs.
     * 日文界面把假名页移到两种拉丁字母页之前。 */
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    int japanese[3] = { 16, 16, -32 };
    int other[3];
    int *offsets;
    ZeroBytes(other, sizeof(other));
    offsets = SYSTEM_LANGUAGE == JAPANESE ? japanese : other;
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    struct TabOffsets japanese = NameTabOffsets;
    int other[3];
    int *offsets;
    ZeroBytes(other, sizeof(other));
    offsets = SYSTEM_LANGUAGE == JAPANESE ? japanese.values : other;
#endif

    palette = GetChatKeyboardPage() == 0 ? 15 : 2;
    DrawCellPaletteMode(list, CELLS, 11, 0, offsets[0] + y, palette, 1);
    palette = GetChatKeyboardPage() == 2 ? 15 : 2;
    DrawCellPaletteMode(list, CELLS, 12, 0, offsets[1] + y, palette, 1);
    palette = GetChatKeyboardPage() == 1 ? 15 : 2;
    DrawCellPaletteMode(list, CELLS, 13, 0, offsets[2] + y, palette, 1);
    palette = GetChatKeyboardPage() == 3 ? 15 : 2;
    DrawCellPaletteMode(list, CELLS, 14, 0, y, palette, 1);
    palette = GetChatKeyboardPage() == 4 ? 15 : 2;
    DrawCellPaletteMode(list, CELLS, 15, 0, y, palette, 1);
    for (i = 0; i < 10; i++) {
        int cell = IsProfileCursorAt(i) ? 10 : i;
        DrawBlendedCell(list, CELLS, cell, cell == 10 ? i * 16 : 0, y, 1);
    }
    DrawBlendedCell(list, CELLS, 21, 0, y, 1);
    DrawBlendedCell(list, CELLS, 20, 0, y, 1);
}

static u16 NameFadeIn(int frame, int duration)
{
    return (frame << 4) / duration;
}

static u16 NameFadeOut(int frame, int duration)
{
    return ((duration - frame) << 4) / duration;
}

static int NameSavePressed(void)
{
    struct KeyCorner corners[4];
    GetKeyCorners(corners);
    if (CheckButtonRelease(&NameButtons, SAVE) ||
        ((GetChatKeys() & KEY_A) && corners[0].x == 144 && corners[0].y == 145)) {
        /* Names cannot consist solely of spaces. / 昵称不能全为空格。 */
        if (HasProfileText()) {
            PlayUiSound(SFX_CONFIRM);
            return 1;
        }
        PlayUiSound(SFX_INVALID);
        return 0;
    }
    return 0;
}

static int NameCancelPressed(void)
{
    struct KeyCorner corners[4];
    GetKeyCorners(corners);
    if (CheckButtonRelease(&NameButtons, CANCEL))
        return 1;
    if ((GetChatKeys() & KEY_A) && corners[0].x == 44 && corners[0].y == 145)
        return 1;
    return 0;
}
