#include "cell_resources.h"

struct DownloadCellsData {
    struct CellResource header;
    struct CellInfo cells[11];
    struct CellPart parts[12];
    unsigned char tiles[11776];
};

const struct DownloadCellsData DownloadCells = {
    CELL_HEADER(DownloadCellsData),
    /* Width, height, first part, count. / 宽、高、首部件索引和部件数。 */
    {
        { 32, 32, 0, 1 }, { 32, 32, 1, 1 }, { 32, 32, 2, 1 }, { 32, 32, 3, 1 },
        { 32, 32, 4, 1 }, { 32, 32, 5, 1 }, { 32, 32, 6, 1 }, { 64, 64, 7, 1 },
        { 64, 64, 8, 1 }, { 128, 32, 9, 2 }, { 64, 64, 11, 1 },
    },
    {
        PART(OBJ_32x32, 0, 0, FLIP_NONE, 15, 0, 4),
        PART(OBJ_32x32, 0, 0, FLIP_NONE, 15, 4, 4),
        PART(OBJ_32x32, 0, 0, FLIP_NONE, 15, 8, 4),
        PART(OBJ_32x32, 0, 0, FLIP_NONE, 15, 12, 4),
        PART(OBJ_32x32, 0, 0, FLIP_NONE, 15, 16, 4),
        PART(OBJ_32x32, 0, 0, FLIP_NONE, 15, 20, 4),
        PART(OBJ_32x32, 0, 0, FLIP_NONE, 15, 24, 4),
        PART(OBJ_64x64, 0, 0, FLIP_NONE, 15, 28, 16),
        PART(OBJ_64x64, 0, 0, FLIP_NONE, 15, 44, 16),
        PART(OBJ_64x32, 0, 0, FLIP_NONE, 7, 60, 8),
        PART(OBJ_64x32, 64, 0, FLIP_NONE, 7, 68, 8),
        PART(OBJ_64x64, 0, 0, FLIP_NONE, 15, 76, 16),
    },
    {
#include "download_cells.4bpp.inc"
    }
};
