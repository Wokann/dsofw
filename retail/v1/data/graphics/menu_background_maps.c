#include "graphics_resources.h"

const unsigned short BgMap0[32 * 32] = {
#include "map_00.tilemap.inc"
};

/* The theme menu updates the palette and tiles in RAM. / 主题菜单会改写色板号和图块号。 */
unsigned short BgMap1[32 * 32] = {
#include "map_01.tilemap.inc"
};
