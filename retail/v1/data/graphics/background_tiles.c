#include "graphics_resources.h"

const unsigned char BgTiles0[] = {
#if FW_REGION == INTL || FW_REGION == IQUE
    #include "bg_00.4bpp.inc"
#elif FW_REGION == KOR
    /* Blank tile 0. / 空白图块 0。 */
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
#include "bg_00_ko.4bpp.inc"
#endif
};
