#include "nitro/mi.h"
#include "types.h"
#include "arm9/cache.h"
#include "system_language.h"
#include "graphics_resources.h"
#include "keyboard.h"
#include "font.h"

enum { KEYBOARD_WIDTH = 200, KEYBOARD_HEIGHT = 88 };
int KeyboardReady;
int KeyboardY, KeyboardX;
const u16 *SmallKana[2], *SemiVoicedKana[2], *VoicedKana[2];
struct Keyboard ActiveKeyboard;
unsigned long KeyboardBaseTiles[KEYBOARD_TILES][8];
unsigned long KeyboardTiles[KEYBOARD_TILES][8];
unsigned long LatinTiles[KEYBOARD_TILES][8];

extern const struct Key AsciiKeys_End[], KanaKeys_End[], SymbolKeys_End[];

static u16 FirstCharacterKey(const struct KeyboardPage *page);

static inline void ShadeLatinKey(const struct Key *key)
{
    ShadeKeyRect(&LatinTiles[0][0], KEYBOARD_WIDTH, 2, key->x, key->y + 1,
                 key->x + key->width, key->y + key->height + 1);
}

static inline void ShadePressedKey(const struct Key *key)
{
    ShadeKeyRect(&KeyboardTiles[0][0], KEYBOARD_WIDTH, 8, key->x, key->y,
                 key->x + key->width, key->y + key->height);
}

static inline void OutlineKey(const struct Key *key)
{
    ShadeKeyRect(&KeyboardTiles[0][0], KEYBOARD_WIDTH, 8, key->x, key->y,
                 key->x + key->width, key->y + 1);
    ShadeKeyRect(&KeyboardTiles[0][0], KEYBOARD_WIDTH, 8, key->x, key->y + key->height - 1,
                 key->x + key->width, key->y + key->height);
    ShadeKeyRect(&KeyboardTiles[0][0], KEYBOARD_WIDTH, 8, key->x, key->y + 1,
                 key->x + 1, key->y + key->height - 1);
    ShadeKeyRect(&KeyboardTiles[0][0], KEYBOARD_WIDTH, 8, key->x + key->width - 1, key->y + 1,
                 key->x + key->width, key->y + key->height - 1);
}

static u16 FirstCharacterKey(const struct KeyboardPage *page)
{
    u16 i;
    for (i = 0; i < page->keyCount; i++) {
        if (page->keys[i].code == page->specialKeys + 1)
            return i;
    }
    return 0;
}

const struct Key *FindKeyAt(struct Keyboard *keyboard, int x, int y)
{
    const struct Key *keys = keyboard->page->keys;
    int count = keyboard->page->keyCount;
    int i;
    for (i = 0; i < count; i++) {
        const struct Key *key = &keys[i];
        if (KeyboardY + key->y <= y && y < KeyboardY + (key->y + key->height) &&
            KeyboardX + key->x <= x && x < KeyboardX + (key->x + key->width))
            return key;
    }
    if (keyboard->menuMode) {
        for (i = 0; i < sizeof(KeyboardMasks) / sizeof(*KeyboardMasks); i++) {
            const struct Key *key = &KeyboardMasks[i];
            if (KeyboardY + key->y <= y && y < KeyboardY + (key->y + key->height) &&
                KeyboardX + key->x <= x && x < KeyboardX + (key->x + key->width))
                return key;
        }
    }
    return 0;
}

void RefreshKeyboard(struct Keyboard *keyboard)
{
    struct TextSurface surface;
    int height = GetDefaultFont()->size.height;
    const struct KeyboardPage *page = keyboard->page;
    int dx, i;
    u16 first;
    MIi_CpuCopyFast(page->tiles, KeyboardBaseTiles, sizeof(KeyboardBaseTiles));
    InitTextSurface(&surface, KeyboardBaseTiles, KEYBOARD_WIDTH, KEYBOARD_HEIGHT, 0, GetSystemFonts());
    first = FirstCharacterKey(keyboard->page);
    for (i = 0; i < page->keyCount - first; i++) {
        const struct Key *key = &page->keys[first + i];
        u16 ch = keyboard->characters[i];
        int advance = GetGlyphAdvance(GetDefaultFont(), ch);
        dx = key->x + key->width / 2 - advance / 2 - GetGlyphLeft(GetDefaultFont(), ch);
        int dy = key->y + key->height / 2 - height / 2;
        DrawCharacter(GetDefaultFont(), &surface, dx, dy, ch, 7);
    }
}

void DrawKeyboardSelection(struct Keyboard *keyboard)
{
    const struct KeyboardPage *page = keyboard->page;
    const struct Key *key;
    MIi_CpuCopyFast(KeyboardBaseTiles, KeyboardTiles, sizeof(KeyboardTiles));
    /* Keep the shift key lit. Outline a pressed key when the pen leaves it.
     * 保持切换键高亮，笔尖移出原键时只显示边框。 */
    if (keyboard->shift)
        ShadePressedKey(&page->keys[keyboard->shift - 1]);
    key = keyboard->pressed;
    if (key && keyboard->hover && keyboard->hover->code != keyboard->shift &&
        key->code != keyboard->shift && key->code != 0) {
        if (key->code == keyboard->hover->code) {
            do {
                ShadePressedKey(key);
                key += key->next;
            } while (key != keyboard->pressed);
        } else {
            do {
                OutlineKey(key);
                key += key->next;
            } while (key != keyboard->pressed);
        }
    }
}

void SetGlyphDropHandler(void (*place)(struct ChatCanvas *, u16, int, int), struct ChatCanvas *canvas)
{
    ActiveKeyboard.drop = place;
    ActiveKeyboard.canvas = canvas;
}

int SameKeyHeld(struct Keyboard *keyboard)
{
    int same = 0;
    int touching = 0;
    if (keyboard->pressed && keyboard->hover)
        touching = 1;
    if (touching && keyboard->hover->code == keyboard->pressed->code)
        same = 1;
    return same;
}

void BuildKeyboardMap(u16 (*tiles)[32], int palette, int firstTile)
{
    int x, y;
    /* Tile 275 is the blank tile after the 25 by 11 image.
     * 第 275 号是紧跟 25×11 键盘图的空白图块。 */
    volatile u16 blank = 25 * 11;
    MIi_CpuClear16(blank, tiles, 32 * 32 * sizeof(u16));
    for (y = 0; y < 11; y++) {
        for (x = 0; x < 25; x++)
            tiles[y][x] = (palette << 12) | (firstTile + y * 25 + x);
    }
    CleanDataCacheRange(tiles, 32 * 32 * sizeof(u16));
}

u16 GetKeyPreview(void)
{
    return ActiveKeyboard.lastChar;
}

void InitKeyboard(int x, int y, int menuMode)
{
    KeyboardX = (u16)x;
    KeyboardY = (u16)y;
    ActiveKeyboard.activateCursor = 0;
    ActiveKeyboard.menuMode = menuMode;
    /* Reopening the keyboard changes its origin and mode but keeps the active page.
     * 再次打开时只更新位置和输入模式，保留当前键盘页。 */
    if (!KeyboardReady) {
        const struct Key *key;
        KeyboardReady = 1;
        VoicedKana[0] = SemiVoicedKana[0] = SmallKana[0] = KanaForms[0];
        VoicedKana[1] = KanaForms[1];
        SemiVoicedKana[1] = KanaForms[2];
        SmallKana[1] = KanaForms[3];
        /* Latin hides the final three symbol keys.
         * 拉丁字母页共用符号键表，但不响应末尾三个键。 */
        KeyboardPages[0].keyCount = ((u32)AsciiKeys_End - (u32)AsciiKeys) / sizeof(struct Key);
        KeyboardPages[1].keyCount = ((u32)KanaKeys_End - (u32)KanaKeys) / sizeof(struct Key);
        KeyboardPages[2].keyCount = ((u32)SymbolKeys_End - (u32)SymbolKeys) / sizeof(struct Key) - 3;
        KeyboardPages[3].keyCount = ((u32)SymbolKeys_End - (u32)SymbolKeys) / sizeof(struct Key);
        KeyboardPages[4].keyCount = ((u32)SymbolKeys_End - (u32)SymbolKeys) / sizeof(struct Key);
        MIi_CpuCopy32(BgTiles2, LatinTiles, BgTiles2_End - BgTiles2);
        key = &KeyboardPages[3].keys[55];
        ShadeLatinKey(&key[0]);
        ShadeLatinKey(&key[1]);
        ShadeLatinKey(&key[2]);
        ActiveKeyboard.drop = 0;
        ActiveKeyboard.canvas = 0;
        if (SYSTEM_LANGUAGE == JAPANESE) {
            ActiveKeyboard.cursor = &KeyboardPages[1].keys[KeyboardPages[1].specialKeys];
            SwitchKeyboardPage(1);
        } else {
            ActiveKeyboard.cursor = &KeyboardPages[0].keys[KeyboardPages[0].specialKeys];
            SwitchKeyboardPage(0);
        }
    }
}
