#include "cell_resources.h"

struct MenuOverlayCellsData {
    struct CellResource header;
    struct CellInfo cells[1];
    struct CellPart parts[4];
    unsigned char tiles[256];
};

const struct MenuOverlayCellsData MenuOverlayCells = {
    CELL_HEADER(MenuOverlayCellsData),
    /* Width, height, first part, count. / 宽、高、首部件索引和部件数。 */
    {
        { 16, 16, 0, 4 },
    },
    {
        PART(OBJ_8x8, 0, 0, FLIP_NONE, 0, 0, 0),
        PART(OBJ_8x8, 0, 8, FLIP_NONE, 0, 1, 0),
        PART(OBJ_8x8, 8, 0, FLIP_X, 0, 0, 0),
        PART(OBJ_8x8, 8, 8, FLIP_X, 0, 1, 0),
    },
    {
#include "menu_overlay.4bpp.inc"
    }
};
