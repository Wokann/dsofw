#include "graphics_resources.h"

const unsigned short BgMap4[32 * 32] = {
#include "map_04.tilemap.inc"
};

const unsigned short BgMap5[32 * 32] = {
#if FW_REGION == INTL || FW_REGION == IQUE
    #include "map_05.tilemap.inc"
#elif FW_REGION == KOR
    #include "map_05_ko.tilemap.inc"
#endif
};
