#include "graphics_resources.h"

const unsigned short BgMap2[32 * 32] = {
#include "map_02.tilemap.inc"
};

const unsigned short BgMap3[32][32] = {
#if FW_REGION == INTL || FW_REGION == IQUE
    #include "map_03.tilemap.inc"
#elif FW_REGION == KOR
    #include "map_03_ko.tilemap.inc"
#endif
};
