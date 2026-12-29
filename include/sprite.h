#ifndef SPRITE_H
#define SPRITE_H

/* Shape and size occupy the same bits as in the first two OAM halfwords.
 * 形状与尺寸保留在 OAM 前两个半字的对应位上。 */
enum SpriteShape {
    OBJ_8x8 = 0, OBJ_16x16 = 0x40000000, OBJ_32x32 = (int)0x80000000, OBJ_64x64 = (int)0xc0000000,
    OBJ_16x8 = 0x4000, OBJ_32x8 = 0x40004000, OBJ_32x16 = (int)0x80004000, OBJ_64x32 = (int)0xc0004000,
    OBJ_8x16 = 0x8000, OBJ_8x32 = 0x40008000, OBJ_16x32 = (int)0x80008000, OBJ_32x64 = (int)0xc0008000
};

union Sprite {
    struct {
        unsigned long y : 8;
        unsigned long : 2;
        unsigned long mode : 2;
        unsigned long : 2;
        unsigned long shape : 2;
        unsigned long x : 9;
        unsigned long matrix : 5;
        unsigned long size : 2;
        unsigned long tile : 10;
        unsigned long priority : 2;
        unsigned long palette : 4;
        unsigned long affine : 16;
    } attr;
    unsigned short halves[4];
    unsigned long words[2];
};

struct SpriteMatrix {
    int xx, xy, yx, yy;
};

struct SpriteList {
    union Sprite objects[128];
    struct SpriteMatrix matrices[32];
    int count, matrixCount;
    struct {
        const void *resource;
        unsigned long offset;
    } banks[4];
    int bankCount;
    unsigned long size;
};

void InitSpriteList(struct SpriteList *list);
void LoadSpriteResource(struct SpriteList *list, const void *resource);
void ResetSpriteLists(void);
void RefreshFirmwareUiRenderBuffers(void);
void UploadSpriteLists(void);
struct SpriteList *GetMainSpriteList(void);
struct SpriteList *GetSubSpriteList(void);
int DrawFixedCell(struct SpriteList *list, const void *resource, const void *layout, int index);
int DrawCell(struct SpriteList *list, const void *resource, const void *layout,
             int index, int x, int y);
int DrawFixedCellPalette(struct SpriteList *list, const void *resource,
                         const void *layout, int index, int palette);
int DrawCellPalette(struct SpriteList *list, const void *resource,
                    const void *layout, int index, int x, int y, int palette);
int DrawLayoutMode(struct SpriteList *list, const void *resource, const void *layout, int mode);
int DrawFixedCellMode(struct SpriteList *list, const void *resource,
                      const void *layout, int index, int mode);
int DrawBlendedCell(struct SpriteList *list, const void *resource,
                    const void *layout, int index, int x, int y, int mode);
int DrawCellPaletteMode(struct SpriteList *list, const void *resource,
                        const void *layout, int index, int x, int y, int palette, int mode);
int DrawFixedCellPriority(struct SpriteList *list, const void *resource,
                          const void *layout, int index, int priority);
int DrawCellPriority(struct SpriteList *list, const void *resource,
                     const void *layout, int index, int x, int y, int priority);
int DrawFixedCellPalettePriority(struct SpriteList *list, const void *resource,
                                 const void *layout, int index, int palette, int priority);
int DrawCellPalettePriority(struct SpriteList *list, const void *resource,
                            const void *layout, int index, int x, int y, int palette, int priority);
int DrawCellModePriority(struct SpriteList *list, const void *resource,
                         const void *layout, int index, int x, int y, int mode, int priority);
int DrawCellEx(struct SpriteList *list, const void *resource, const void *layout,
               int index, int x, int y, int palette, int mode, int priority);
int AppendSprite(struct SpriteList *list, const union Sprite *sprite,
                 const struct SpriteMatrix *matrix);

struct CellResource {
    char magic[4];
    unsigned short version, count;
    unsigned long cells, parts, tiles, size, unknown18;
};

extern const struct ChatCellsData ChatCells;
extern const struct MenuCellsData MenuCells;
extern const struct MenuOverlayCellsData MenuOverlayCells;
#if FW_REGION == IQUE
extern const struct IQueDownloadCellsData DownloadCells;
#else
extern const struct DownloadCellsData DownloadCells;
#endif
#ifdef EXTEND_8_LANGUAGES
extern const struct IQueDownloadCellsData IQueDownloadCells;
#endif

struct CellInfo {
    unsigned char width, height;
    unsigned short first, count;
};

struct CellPart {
    union Sprite sprite;
    unsigned short tile, wholeBlocks;
};

const struct CellInfo *GetCellInfo(const void *resource, int index);
const struct CellPart *GetCellParts(const void *resource, int index);
int GetCellPartCount(const void *resource, int index);
const void *GetCellTileData(const void *resource);
unsigned long GetCellTileSize(const void *resource);

#endif
