#if FW_REGION == IQUE || defined(EXTEND_8_LANGUAGES)
#include "cell_resources.h"

struct IQueDownloadCellsData {
    struct CellResource header;
    struct CellInfo cells[11];
    struct CellPart parts[16];
    unsigned char tiles[10368];
};

#ifdef EXTEND_8_LANGUAGES
const struct IQueDownloadCellsData IQueDownloadCells = {
#else
const struct IQueDownloadCellsData DownloadCells = {
#endif
    CELL_HEADER(IQueDownloadCellsData),
    /* Width, height, first part, count. / 宽、高、首部件索引和部件数。 */
    {
        { 8, 8, 0, 0 }, { 8, 24, 0, 2 }, { 24, 32, 2, 5 }, { 16, 16, 7, 1 },
        { 16, 16, 8, 1 }, { 32, 32, 9, 1 }, { 32, 32, 10, 1 }, { 64, 64, 11, 1 },
        { 64, 64, 12, 1 }, { 128, 32, 13, 2 }, { 64, 64, 15, 1 },
    },
    {
        PART(OBJ_8x16, 0, 0, FLIP_NONE, 15, 0, 0),
        PART(OBJ_8x8, 0, 16, FLIP_NONE, 15, 1, 0),
        PART(OBJ_16x8, 8, 24, FLIP_NONE, 15, 2, 0),
        PART(OBJ_16x16, 0, 0, FLIP_NONE, 15, 3, 1),
        PART(OBJ_8x16, 16, 0, FLIP_NONE, 15, 4, 0),
        PART(OBJ_16x8, 0, 16, FLIP_NONE, 15, 5, 0),
        PART(OBJ_8x8, 16, 16, FLIP_NONE, 15, 6, 0),
        PART(OBJ_16x16, 0, 0, FLIP_NONE, 15, 7, 1),
        PART(OBJ_16x16, 0, 0, FLIP_NONE, 15, 8, 1),
        PART(OBJ_32x32, 0, 0, FLIP_NONE, 15, 9, 4),
        PART(OBJ_32x32, 0, 0, FLIP_NONE, 15, 13, 4),
        PART(OBJ_64x64, 0, 0, FLIP_NONE, 15, 17, 16),
        PART(OBJ_64x64, 0, 0, FLIP_NONE, 15, 33, 16),
        PART(OBJ_64x32, 0, 0, FLIP_NONE, 7, 49, 8),
        PART(OBJ_64x32, 64, 0, FLIP_NONE, 7, 57, 8),
        PART(OBJ_64x64, 0, 0, FLIP_NONE, 15, 65, 16),
    },
    {
#include "download_cells_ique.4bpp.inc"
    }
};
#endif
