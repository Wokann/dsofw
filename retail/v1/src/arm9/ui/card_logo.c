#include "types.h"
#include "arm9/cache.h"
#include "color.h"
#include "sprite.h"
#include "graphics_load.h"

enum {
    LOGO_COLUMNS = 13,
    LOGO_ROWS = 2,
    LOGO_TILES = LOGO_COLUMNS * LOGO_ROWS,
    LOGO_TILE_BASE = 0x3a0
};

struct LogoData {
    u8 tiles[0x3a0];
    u8 scratch[0x700];
    union Sprite sprites[LOGO_TILES];
};

struct LogoData CardLogo;
const u16 LogoColor = RGB(0, 0, 0);

#define CARD_HEADER ((const u8 *)0x027ffe00)
#define CARD_LOGO (CARD_HEADER + 0xc0)
#define LOGO_SPRITE(row, col) ((CardLogo.sprites + (row) * LOGO_COLUMNS)[col])

void DecodeCardLogo(const void *src, void *dst, int color, void *scratch);

void LoadCardLogo(void)
{
    int col, row;

    DecodeCardLogo(CARD_LOGO, CardLogo.tiles, 8, CardLogo.scratch);
    CleanDataCacheRange(CardLogo.tiles, sizeof(CardLogo.tiles));
    /* Each 32-byte tile occupies a 128-byte OBJ slot. / 每个 32 字节图块占一个 128 字节的 OBJ 槽。 */
    for (row = 0; row < LOGO_TILES; row++)
        LoadMainObjTiles(&CardLogo.tiles[row * 32], LOGO_TILE_BASE * 128 + row * 128, 32);
    LoadMainObjPalette(&LogoColor, 0x1f0, 2);

    for (row = 0; row < LOGO_ROWS; row++) {
        for (col = 0; col < LOGO_COLUMNS; col++) {
            LOGO_SPRITE(row, col).words[0] = ((col * 8 & 511) << 16) | (row * 8 & 255);
            LOGO_SPRITE(row, col).halves[2] = 0xf000 |
                (LOGO_TILE_BASE + (col + row * LOGO_COLUMNS));
        }
    }
}

void DrawCardLogo(int x, int y, int palette)
{
    struct SpriteList *list = GetMainSpriteList();
    int i;

    for (i = 0; i < LOGO_TILES; i++) {
        union Sprite sprite = CardLogo.sprites[i];
        sprite.attr.x += x;
        sprite.attr.y += y;
        if (palette >= 0)
            sprite.attr.palette = palette;
        AppendSprite(list, &sprite, 0);
    }
}
