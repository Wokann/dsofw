#include "types.h"
#include "text_chars.h"
#include "keyboard.h"
#include "ui_sound.h"
#include "profile_input.h"
#include "input.h"
#include "pictochat.h"

#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    struct AsciiPageList { const u16 *items[3]; };
    struct AsciiPageList AsciiPages = {
        { KeyboardChars.ascii[1], KeyboardChars.ascii[2], KeyboardChars.ascii[0] }
    };
#endif

const u16 *KanaForms[4] = {
    KanaText.base, KanaText.voiced, KanaText.semiVoiced, KanaText.small
};

#define HIRAGANA 4u
#define KATAKANA 5u

void SelectAsciiPage(struct Keyboard *keyboard, const u16 **pages);

/* Skip the UTF-16 byte order mark. / 跳过 UTF-16 字节序标记。 */
static inline const u16 *SkipBom(const u16 *keys)
{
    return (const u16 *)((const unsigned char *)keys + sizeof(u16));
}

static void ShadeKeyTile(u32 *tile, u32 color, int left, int top, int right, int bottom);

int IsVoicedKana(u16 ch)
{
    return Utf16StrChr(VoicedKana[1], ch) != 0;
}

int IsSemiVoicedKana(u16 ch)
{
    return Utf16StrChr(SemiVoicedKana[1], ch) != 0;
}

int IsSmallKana(u16 ch)
{
    return Utf16StrChr(SmallKana[1], ch) != 0;
}

void PressKeyboardCursor(void)
{
    ActiveKeyboard.activateCursor = 1;
}

static void ShadeKeyTile(u32 *tile, u32 color, int left, int top, int right, int bottom)
{
    int x, y;
    u32 mask = 0;
    for (x = 0; x < right - left; x++)
        mask |= color << (x * 4);
    mask <<= left * 4;
    /* Leave transparent pixels at palette index zero. / 保持透明像素的色号为零。 */
    for (y = top; y < bottom; y++) {
        u32 add = mask;
        u32 *row = &tile[y];
        u32 pixels = *row;
        if (!(pixels & 0xf0000000)) add &= ~0xf0000000;
        if (!(pixels & 0x0f000000)) add &= ~0x0f000000;
        if (!(pixels & 0x00f00000)) add &= ~0x00f00000;
        if (!(pixels & 0x000f0000)) add &= ~0x000f0000;
        if (!(pixels & 0x0000f000)) add &= ~0x0000f000;
        if (!(pixels & 0x00000f00)) add &= ~0x00000f00;
        if (!(pixels & 0x000000f0)) add &= ~0x000000f0;
        if (!(pixels & 0x0000000f)) add &= ~0x0000000f;
        *row += add;
    }
}

void ShadeKeyRect(u32 *tiles, int width, u32 color, int left, int top, int right, int bottom)
{
    int x, y;
    if (left >= right || top >= bottom)
        return;
    int firstX = left >> 3;
    int lastX = ((right - 1) >> 3) + 1;
    int lastY = ((bottom - 1) >> 3) + 1;
    for (y = top >> 3; y < lastY; y++) {
        for (x = firstX; x < lastX; x++) {
            int l = left - x * 8 < 0 ? 0 : left - x * 8;
            int t = top - y * 8 < 0 ? 0 : top - y * 8;
            int r = right - x * 8 > 8 ? 8 : right - x * 8;
            int b = bottom - y * 8 > 8 ? 8 : bottom - y * 8;
            ShadeKeyTile(tiles + (x + y * (width >> 3)) * 8, color,
                         l, t, r, b);
        }
    }
}

/* After a page change, try the old position before falling back to the first character.
 * 切换键盘页后先沿用原光标位置，未命中时移到首个字符键。 */
void RestoreKeyCursor(struct Keyboard *keyboard)
{
    const struct Key *key = keyboard->cursor;
    int x = ((key->x << 1) + key->width) / 2;
    int y = ((key->y << 1) + key->height) / 2;
    key = FindKeyAt(keyboard, KeyboardX + x + 3, KeyboardY + y - 3);
    if (key)
        keyboard->cursor = key;
    else
        keyboard->cursor = &keyboard->page->keys[keyboard->page->specialKeys];
}

/* The caller passes one direction. Probe from the key edge in eight-pixel steps.
 * 调用方每次传入一个方向，从键帽边缘按 8 像素步长搜索，越界后绕回另一侧。 */
const struct Key *MoveKeyCursor(int keys, const struct Key *key, const struct Key *pageKeys)
{
    int x, y, startX, endX, endY, stepX, stepY;
    PlayUiSound(SFX_TAP);
    if (keys & KEY_UP) {
        stepX = -8;
        stepY = -8;
        startX = KeyboardX + ((key->x << 1) + key->width) / 2;
        endX = startX - 16;
        y = KeyboardY + key->y;
        endY = y - 80;
    } else if (keys & KEY_DOWN) {
        stepX = 8;
        stepY = 8;
        startX = KeyboardX + ((key->x << 1) + key->width) / 2;
        endX = startX + 16;
        y = KeyboardY + (key->y + key->height);
        endY = y + 80;
    } else if (keys & KEY_LEFT) {
        stepX = -8;
        stepY = 8;
        startX = KeyboardX + key->x;
        endX = startX - 80;
        y = KeyboardY + ((key->y << 1) + key->height) / 2;
        endY = y + 16;
    } else if (keys & KEY_RIGHT) {
        stepX = 8;
        stepY = 8;
        startX = KeyboardX + (key->x + key->width);
        endX = startX + 80;
        y = KeyboardY + ((key->y << 1) + key->height) / 2;
        endY = y + 16;
    }
    for (; y != endY; y += stepY) {
        for (x = startX; x != endX; x += stepX) {
            int px = x, py = y;
            const struct Key *next;
            if (x - KeyboardX < 0)
                px += 200;
            else if (x - KeyboardX > 200)
                px -= 200;
            if (y - KeyboardY < 0)
                py += 106;
            else if (y - KeyboardY > 106)
                py -= 106;
            next = FindKeyAt(&ActiveKeyboard, px, py);
            if (next && next != key)
                return next;
        }
    }
    return key;
}

void UseAsciiKeyboard(struct Keyboard *keyboard)
{
    keyboard->page = &KeyboardPages[0];
    keyboard->characters = SkipBom(KeyboardChars.ascii[1]);
}

void UseKanaKeyboard(struct Keyboard *keyboard)
{
    keyboard->page = &KeyboardPages[1];
    keyboard->characters = SkipBom(KeyboardChars.hiragana);
    keyboard->shift = HIRAGANA;
}

void UseLatinKeyboard(struct Keyboard *keyboard)
{
    keyboard->page = &KeyboardPages[2];
    keyboard->characters = SkipBom(KeyboardChars.latin);
}

void UseSymbolsKeyboard(struct Keyboard *keyboard)
{
    keyboard->page = &KeyboardPages[3];
    keyboard->characters = SkipBom(KeyboardChars.symbols);
}

void UseNumericKeyboard(struct Keyboard *keyboard)
{
    keyboard->page = &KeyboardPages[4];
    keyboard->characters = SkipBom(KeyboardChars.numeric);
}

void SwitchKanaPage(struct Keyboard *keyboard)
{
    if (keyboard->mode >= HIRAGANA && keyboard->mode <= KATAKANA) {
        switch (keyboard->mode) {
        case HIRAGANA:
            keyboard->characters = SkipBom(KeyboardChars.hiragana);
            keyboard->shift = HIRAGANA;
            break;
        case KATAKANA:
            keyboard->characters = SkipBom(KeyboardChars.katakana);
            keyboard->shift = KATAKANA;
            break;
        }
        RefreshKeyboard(keyboard);
    }
}

void SwitchAsciiPage(struct Keyboard *keyboard)
{
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    const u16 *pages[] = { KeyboardChars.ascii[1], KeyboardChars.ascii[2], KeyboardChars.ascii[0] };
    SelectAsciiPage(keyboard, pages);
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    struct AsciiPageList pages = AsciiPages;
    SelectAsciiPage(keyboard, pages.items);
#endif
}

void KeepLatinPage(struct Keyboard *keyboard)
{
}

void SelectAsciiPage(struct Keyboard *keyboard, const u16 **pages)
{
    /* The same state field selects a kana page or the three ASCII key maps.
     * 假名和英文键盘共用同一个切换状态。 */
    switch (keyboard->shift) {
    case 0:
        if (keyboard->mode == 4)
            keyboard->shift = 4;
        else if (keyboard->mode == 5)
            keyboard->shift = 5;
        break;
    case 4:
        if (keyboard->mode == 4)
            keyboard->shift = 0;
        else if (keyboard->mode == 5)
            keyboard->shift = 5;
        else
            keyboard->shift = 0;
        break;
    case 5:
        if (keyboard->mode == 4)
            keyboard->shift = 4;
        else if (keyboard->mode == 5)
            keyboard->shift = 0;
        break;
    }
    switch (keyboard->shift) {
    case 0: keyboard->characters = SkipBom(pages[0]); break;
    case 4: keyboard->characters = SkipBom(pages[1]); break;
    case 5: keyboard->characters = SkipBom(pages[2]); break;
    }
    RefreshKeyboard(keyboard);
}

/* Latin and symbol pages have no alternate key map.
 * 拉丁字母页与符号页无需切换键位。 */
void KeepSymbolPage(struct Keyboard *keyboard)
{
}

u16 ToggleMappedKey(const u16 **tables, u16 ch)
{
    int i;
    for (i = 0; i < 2; i++) {
        const u16 *match = Utf16StrChr(tables[i], ch);
        if (match) {
            u16 value = tables[1 - i][match - tables[i]];
            if (value != TEXT_FULLWIDTH_SPACE)
                return value;
            return ch;
        }
    }
    return ch;
}

void PlayKeySound(u16 code)
{
    if (code == 1) {
        if (!ActiveKeyboard.menuMode || GetProfileInputLength())
            PlayUiSound(SFX_BACKSPACE_DOWN);
    } else if (code == 2) {
        if (ActiveKeyboard.menuMode)
            PlayUiSound(SFX_INVALID);
        else
            PlayUiSound(SFX_ENTER_DOWN);
    } else if (code && code <= ActiveKeyboard.page->specialKeys) {
        PlayUiSound(SFX_KEY_DOWN);
    } else if (code) {
        PlayUiSound(SFX_KEY_DOWN);
    }
}

void CaptureReleasedKey(struct Keyboard *keyboard)
{
    const struct Key *key = FindKeyAt(keyboard, GetTouchX(), GetTouchY());
    if (keyboard->pressed && (!key || keyboard->pressed != key)) {
        u16 ch = GetKeyCharacter(keyboard, keyboard->pressed->code);
        if (ch >= 0x20)
            keyboard->lastChar = ch;
    }
}
