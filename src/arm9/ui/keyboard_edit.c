#include "types.h"
#include "arm9/cache.h"
#include "text_chars.h"
#include "system_language.h"
#include "keyboard.h"
#include "ui_sound.h"
#include "profile_input.h"
#include "input.h"
#include "pictochat.h"

/* The two menu-only hit areas sit below the keyboard. / 菜单额外使用键盘下方的两个触摸区域。 */
struct PageOrder { int items[5]; };
struct PageCycle { int items[2][5]; };
#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    struct PageCycle KeyboardCycle = { {
        { 2, 0, 3, 4, 1 },
        { 2, 3, 1, 4, 0 }
    } };
    struct PageOrder KeyboardOrder = { { 0, 2, 1, 3, 4 } };
#endif

struct Key KeyboardMasks[2] = {
    { 104, 89, 92, 13, 0, 0 },
    {   4, 89, 92, 13, 0, 0 }
};

static inline void PlayTouchSound(struct Keyboard *keyboard, u16 code, int released)
{
    if (code == 1) {
        if (!keyboard->menuMode || GetProfileInputLength())
            PlayUiSound(released ? SFX_BACKSPACE_UP : SFX_BACKSPACE_DOWN);
    } else if (code == 2) {
        if (!keyboard->menuMode)
            PlayUiSound(released ? SFX_ENTER_UP : SFX_ENTER_DOWN);
    } else if (code && code <= keyboard->page->specialKeys) {
        PlayUiSound(released ? SFX_KEY_UP : SFX_KEY_DOWN);
    } else if (code) {
        PlayUiSound(released ? SFX_KEY_UP : SFX_KEY_DOWN);
    }
}

void SwitchKeyboardPage(int page)
{
    ActiveKeyboard.pageIndex = page;
    ActiveKeyboard.pressed = 0;
    ActiveKeyboard.hover = 0;
    ActiveKeyboard.mode = 0;
    ActiveKeyboard.character = 0;
    ActiveKeyboard.shift = 0;
    ActiveKeyboard.lastChar = 0;
    InitRepeatTimer(&ActiveKeyboard.repeat, 40, 5);
    switch (page) {
    case 0: UseAsciiKeyboard(&ActiveKeyboard); break;
    case 1: UseKanaKeyboard(&ActiveKeyboard); break;
    case 2: UseLatinKeyboard(&ActiveKeyboard); break;
    case 3: UseSymbolsKeyboard(&ActiveKeyboard); break;
    case 4: UseNumericKeyboard(&ActiveKeyboard); break;
    }
    RefreshKeyboard(&ActiveKeyboard);
    DrawKeyboardSelection(&ActiveKeyboard);
    RestoreKeyCursor(&ActiveKeyboard);
}

void SetChatKeyboardPage(int button)
{
    struct PageOrder order =
    #if FW_REGION == INTL && FW_INTL_VERSION < 3
        { { 0, 2, 1, 3, 4 } };
    #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
        KeyboardOrder;
    #endif
    if (SYSTEM_LANGUAGE == JAPANESE) {
        order.items[0] = 1;
        order.items[1] = 0;
        order.items[2] = 2;
    }
    SwitchKeyboardPage(order.items[button]);
    PlayUiSound(SFX_KEYBOARD_PAGE);
}

void CycleKeyboardPage(void)
{
    /* Rows give the next page for Japanese and all other languages.
     * 两行分别记录日语和其他语言下各页的切换目标。 */
    struct PageCycle next =
#if FW_REGION == INTL && FW_INTL_VERSION < 3
        { {
        { 2, 0, 3, 4, 1 },
        { 2, 3, 1, 4, 0 }
    } };
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
        KeyboardCycle;
#endif

    if (SYSTEM_LANGUAGE == JAPANESE)
        SwitchKeyboardPage(next.items[0][GetChatKeyboardPage()]);
    else
        SwitchKeyboardPage(next.items[1][GetChatKeyboardPage()]);
    PlayUiSound(SFX_KEYBOARD_PAGE);
}

int GetChatKeyboardPage(void)
{
    return ActiveKeyboard.pageIndex;
}

/* A drag passes the preview character and release coordinates to the canvas.
 * 拖出键帽后，松笔时把预览字符和落点传给画布。 */
void UpdateKeyboardInput(void)
{
    ActiveKeyboard.mode = 0;
    ActiveKeyboard.character = 0;
    if (ActiveKeyboard.activateCursor) {
        ActiveKeyboard.activateCursor = 0;
        ActiveKeyboard.mode = ActiveKeyboard.cursor->code;
        if (ActiveKeyboard.cursor->code)
            PlayKeySound(ActiveKeyboard.mode);
    } else if (GetChatKeys() & KEY_B) {
        ActiveKeyboard.mode = 1;
        if (!ActiveKeyboard.menuMode || GetProfileInputLength())
            PlayUiSound(SFX_BACKSPACE_DOWN);
    } else if (GetChatKeys() & KEY_X) {
        if (ActiveKeyboard.pageIndex == 0) {
            if (ActiveKeyboard.shift == 0)
                ActiveKeyboard.mode = 4;
            else if (ActiveKeyboard.shift == 4)
                ActiveKeyboard.mode = 5;
            else if (ActiveKeyboard.shift == 5)
                ActiveKeyboard.mode = 5;
        }
        PlayUiSound(SFX_KEY_DOWN);
    } else if (GetChatKeys() & KEY_UP) {
        ActiveKeyboard.cursor = MoveKeyCursor(KEY_UP, ActiveKeyboard.cursor, ActiveKeyboard.page->keys);
    } else if (GetChatKeys() & KEY_DOWN) {
        ActiveKeyboard.cursor = MoveKeyCursor(KEY_DOWN, ActiveKeyboard.cursor, ActiveKeyboard.page->keys);
    } else if (GetChatKeys() & KEY_LEFT) {
        ActiveKeyboard.cursor = MoveKeyCursor(KEY_LEFT, ActiveKeyboard.cursor, ActiveKeyboard.page->keys);
    } else if (GetChatKeys() & KEY_RIGHT) {
        ActiveKeyboard.cursor = MoveKeyCursor(KEY_RIGHT, ActiveKeyboard.cursor, ActiveKeyboard.page->keys);
    } else if (KeysPressed(KEY_START) && ActiveKeyboard.menuMode) {
        ActiveKeyboard.cursor = KeyboardMasks;
    }

    if (TouchPressed())
        ActiveKeyboard.hover = FindKeyAt(&ActiveKeyboard, GetTouchX(), GetTouchY());
    if (GetTouchState() == 1) {
        ActiveKeyboard.pressed = FindKeyAt(&ActiveKeyboard, GetTouchX(), GetTouchY());
        if (ActiveKeyboard.pressed)
            PlayTouchSound(&ActiveKeyboard, ActiveKeyboard.pressed->code, 0);
    } else if (GetTouchState() == 3) {
        if (ActiveKeyboard.pressed && !HasRepeated(&ActiveKeyboard.repeat)) {
            const struct Key *key = FindKeyAt(&ActiveKeyboard, GetTouchX(), GetTouchY());
            if (key && key->code == ActiveKeyboard.pressed->code) {
                ActiveKeyboard.mode = ActiveKeyboard.pressed->code;
                PlayTouchSound(&ActiveKeyboard, ActiveKeyboard.pressed->code, 1);
            }
        }
        if (ActiveKeyboard.drop && ActiveKeyboard.lastChar)
            ActiveKeyboard.drop(ActiveKeyboard.canvas, ActiveKeyboard.lastChar, GetTouchX(), GetTouchY());
        ActiveKeyboard.lastChar = 0;
        ActiveKeyboard.pressed = 0;
    }
    if (SameKeyHeld(&ActiveKeyboard)) {
        TickRepeatTimer(&ActiveKeyboard.repeat);
        if (RepeatDue(&ActiveKeyboard.repeat)) {
            ActiveKeyboard.mode = ActiveKeyboard.pressed->code;
            PlayTouchSound(&ActiveKeyboard, ActiveKeyboard.pressed->code, 0);
        }
    } else {
        ResetRepeatTimer(&ActiveKeyboard.repeat);
    }
    CaptureReleasedKey(&ActiveKeyboard);
    ActiveKeyboard.character = GetKeyCharacter(&ActiveKeyboard, ActiveKeyboard.mode);
    if (ActiveKeyboard.mode)
        ActiveKeyboard.page->switchPage(&ActiveKeyboard);
    DrawKeyboardSelection(&ActiveKeyboard);
}

u16 GetKeyboardCharacter(void)
{
    return ActiveKeyboard.character;
}

u16 GetKeyCharacter(struct Keyboard *keyboard, u16 code)
{
    if (code == 0)
        return 0;
    if (code <= keyboard->page->specialKeys) {
        switch (code) {
        case 1: return 8;
        case 2: return TEXT_NEWLINE;
        case 3:
            if (keyboard->pageIndex == 1)
                return TEXT_FULLWIDTH_SPACE;
            return TEXT_SPACE;
        case 6:
            if (keyboard->pageIndex == 1)
                return 7;
            break;
        case 7:
            if (keyboard->pageIndex == 1)
                return 9;
            break;
        case 8:
            if (keyboard->pageIndex == 1)
                return 11;
            break;
        default: return 0;
        }
    } else {
        u16 ch = keyboard->characters[code - keyboard->page->specialKeys - 1];
        if (ch > TEXT_SPACE)
            return ch;
        return 0;
    }
    return 0;
}

int IsKeyHeld(void)
{
    return ActiveKeyboard.pressed != 0;
}

void *GetKeyboardTiles(void)
{
    CleanDataCacheRange(KeyboardTiles, sizeof(KeyboardTiles));
    return KeyboardTiles;
}

int GetKeyboardTileSize(void)
{
    return sizeof(KeyboardTiles);
}

void GetKeyCorners(struct KeyCorner *corners)
{
    corners[0].x = KeyboardX + ActiveKeyboard.cursor->x;
    corners[0].y = KeyboardY + ActiveKeyboard.cursor->y;
    corners[1].x = KeyboardX + (ActiveKeyboard.cursor->x + ActiveKeyboard.cursor->width);
    corners[1].y = KeyboardY + ActiveKeyboard.cursor->y;
    corners[2].x = KeyboardX + ActiveKeyboard.cursor->x;
    corners[2].y = KeyboardY + (ActiveKeyboard.cursor->y + ActiveKeyboard.cursor->height);
    corners[3].x = KeyboardX + (ActiveKeyboard.cursor->x + ActiveKeyboard.cursor->width);
    corners[3].y = KeyboardY + (ActiveKeyboard.cursor->y + ActiveKeyboard.cursor->height);
}

/* If the alternate form is missing, keep the original character.
 * 没有对应浊音时，保留原字符及其半浊音或小写形式。 */
u16 ToggleVoicedKana(u16 ch)
{
    if (ch == TEXT_FULLWIDTH_SPACE)
        return ch;
    if (IsSemiVoicedKana(ch)) {
        u16 base = ToggleSemiVoicedKana(ch);
        u16 mapped = ToggleMappedKey(VoicedKana, base);
        return mapped != base ? mapped : ch;
    }
    if (IsSmallKana(ch)) {
        u16 base = ToggleSmallKana(ch);
        u16 mapped = ToggleMappedKey(VoicedKana, base);
        return mapped != base ? mapped : ch;
    }
    return ToggleMappedKey(VoicedKana, ch);
}

u16 ToggleSemiVoicedKana(u16 ch)
{
    if (ch == TEXT_FULLWIDTH_SPACE)
        return ch;
    if (IsVoicedKana(ch)) {
        u16 base = ToggleVoicedKana(ch);
        u16 mapped = ToggleMappedKey(SemiVoicedKana, base);
        return mapped != base ? mapped : ch;
    }
    return ToggleMappedKey(SemiVoicedKana, ch);
}

u16 ToggleSmallKana(u16 ch)
{
    if (ch == TEXT_FULLWIDTH_SPACE)
        return ch;
    if (IsVoicedKana(ch)) {
        u16 base = ToggleVoicedKana(ch);
        u16 mapped = ToggleMappedKey(SmallKana, base);
        return mapped != base ? mapped : ch;
    }
    return ToggleMappedKey(SmallKana, ch);
}
