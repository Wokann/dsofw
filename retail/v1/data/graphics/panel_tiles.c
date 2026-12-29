#include "graphics_resources.h"

const unsigned char BgTiles1[] = {
#include "bg_01.4bpp.inc"
};

/* Each keyboard ends with one blank tile. / 每张键盘图末尾各留一个空图块。 */
const unsigned char AsciiTiles[(25 * 11 + 1) * 32] = {
#include "keyboard_ascii.4bpp.inc"
};

const unsigned char KanaTiles[(25 * 11 + 1) * 32] = {
#include "keyboard_kana.4bpp.inc"
};

const unsigned char BgTiles2[(25 * 11 + 1) * 32] = {
#include "keyboard_latin.4bpp.inc"
};
