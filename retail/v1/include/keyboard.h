#ifndef KEYBOARD_H
#define KEYBOARD_H

#include "utf16.h"
#include "repeat_timer.h"

struct Keyboard;
struct ChatCanvas;

struct Key {
    unsigned char x, y, width, height;
    short next;  /* Relative index of the next rectangle. / 同一按键下一矩形的相对下标。 */
    u16 code;
};

struct KeyboardPage {
    const struct Key *keys;
    const void *tiles;
    void (*switchPage)(struct Keyboard *keyboard);
    u16 specialKeys, keyCount;
};

struct Keyboard {
    const struct Key *pressed;
    const struct Key *hover;
    const struct KeyboardPage *page;
    void (*drop)(struct ChatCanvas *canvas, u16 ch, int x, int y);
    struct ChatCanvas *canvas;
    const u16 *characters;
    struct RepeatTimer repeat;
    u16 mode, character, lastChar, shift;
    int pageIndex;
    const struct Key *cursor;
    int activateCursor, menuMode;
};

extern struct Keyboard ActiveKeyboard;
const struct Key *FindKeyAt(struct Keyboard *keyboard, int x, int y);
u16 GetKeyCharacter(struct Keyboard *keyboard, u16 code);

struct KeyboardCharacters {
    u16 ascii[3][46];
    u16 latin[56];
    u16 hiragana[52];
    u16 katakana[52];
    u16 numeric[56];
    u16 symbols[56];
};

extern const struct KeyboardCharacters KeyboardChars;

struct KanaTable {
    u16 voiced[60];
    u16 semiVoiced[60];
    u16 small[60];
    u16 base[60];
};

extern struct KanaTable KanaText;
extern const u16 *KanaForms[4];
u16 NextKanaForm(u16 ch);

extern int KeyboardX, KeyboardY;
extern const u16 *VoicedKana[2], *SemiVoicedKana[2], *SmallKana[2];
const struct Key *MoveKeyCursor(int direction, const struct Key *key, const struct Key *pageKeys);
void RestoreKeyCursor(struct Keyboard *keyboard);
void PressKeyboardCursor(void);
void ShadeKeyRect(unsigned long *tiles, int width, unsigned long color, int left, int top, int right, int bottom);
int IsSmallKana(u16 ch);
int IsSemiVoicedKana(u16 ch);
int IsVoicedKana(u16 ch);

enum { KEYBOARD_TILES = 25 * 11 + 1 };

struct KeyCorner {
    short x, y;
};

extern unsigned long KeyboardTiles[KEYBOARD_TILES][8];
extern struct Key KeyboardMasks[2];

u16 ToggleMappedKey(const u16 **tables, u16 ch);
u16 ToggleVoicedKana(u16 ch);
u16 ToggleSemiVoicedKana(u16 ch);
u16 ToggleSmallKana(u16 ch);
void PlayKeySound(u16 code);
void UseAsciiKeyboard(struct Keyboard *keyboard);
void UseKanaKeyboard(struct Keyboard *keyboard);
void UseLatinKeyboard(struct Keyboard *keyboard);
void UseSymbolsKeyboard(struct Keyboard *keyboard);
void UseNumericKeyboard(struct Keyboard *keyboard);
void RefreshKeyboard(struct Keyboard *keyboard);
void DrawKeyboardSelection(struct Keyboard *keyboard);
void CaptureReleasedKey(struct Keyboard *keyboard);
int SameKeyHeld(struct Keyboard *keyboard);
void SwitchKeyboardPage(int page);
int GetChatKeyboardPage(void);

void GetKeyCorners(struct KeyCorner *corners);
void UpdateKeyboardInput(void);
u16 GetKeyboardCharacter(void);
void *GetKeyboardTiles(void);
int GetKeyboardTileSize(void);
int IsKeyHeld(void);
void SetChatKeyboardPage(int button);
void CycleKeyboardPage(void);

extern const struct Key AsciiKeys[], KanaKeys[], SymbolKeys[];
extern unsigned long LatinTiles[KEYBOARD_TILES][8], KeyboardBaseTiles[KEYBOARD_TILES][8];
extern struct KeyboardPage KeyboardPages[5];

void SwitchAsciiPage(struct Keyboard *keyboard);
void SwitchKanaPage(struct Keyboard *keyboard);
void KeepLatinPage(struct Keyboard *keyboard);
void KeepSymbolPage(struct Keyboard *keyboard);
void InitKeyboard(int x, int y, int menuMode);
u16 GetKeyPreview(void);
void BuildKeyboardMap(u16 (*tiles)[32], int palette, int firstTile);
void SetGlyphDropHandler(void (*place)(struct ChatCanvas *, u16, int, int), struct ChatCanvas *canvas);

#endif
