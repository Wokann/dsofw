#include "graphics_resources.h"
#include "keyboard.h"

/* InitKeyboard fills the final count from the linked key table boundaries.
 * 每页末项的按键数由 InitKeyboard 根据链接后的键表边界填写。 */
struct KeyboardPage KeyboardPages[5] = {
    { AsciiKeys,  AsciiTiles, SwitchAsciiPage, 5, 0 },
    { KanaKeys,   KanaTiles,  SwitchKanaPage,  8, 0 },
    { SymbolKeys, LatinTiles, KeepLatinPage,   3, 0 },
    { SymbolKeys, BgTiles2,   KeepSymbolPage,  3, 0 },
    { SymbolKeys, BgTiles2,   KeepSymbolPage,  3, 0 }
};
