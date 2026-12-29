#include "types.h"
#include "bg_control.h"
#include "font.h"

static struct TextSurface SubTextSurface;

void InitSubScreenText(void *context, int bg)
{
    u16 *map = 0;
    u8 *chars = 0;
    u16 i;

    switch (bg) {
    case 1:
        map = (u16 *)GetSubBg0TilemapBase();
        chars = GetSubBg0CharacterBase();
        break;
    case 2:
        map = (u16 *)GetSubBg1TilemapBase();
        chars = GetSubBg1CharacterBase();
        break;
    case 4:
        map = (u16 *)ResolveSubBg2TilemapAddress();
        chars = TryGetSubBg2CharacterBase();
        break;
    case 8:
        map = (u16 *)ResolveSubBg3TilemapAddress();
        chars = TryGetSubBg3CharacterBase();
        break;
    }
    /* Map tiles in screen order. / 按屏幕顺序映射图块。 */
    for (i = 0; i < 32 * 24; i++)
        map[i] = i;
    InitTextSurface(&SubTextSurface, chars, 256, 192, 0, GetSystemFonts());
    DrawTextSurface(&SubTextSurface, context);
}
