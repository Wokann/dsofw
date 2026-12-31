#include "nitro/mi.h"
#include "arm9/cache.h"
#include "graphics_load.h"
#include "ui_controls.h"
#include "messages.h"
#include "message_box.h"
#include "layout.h"

typedef union Sprite OamGroup[4];

struct {
    struct SpriteList main, sub;
    int ready;
} SpriteBuffers;

void Arm9SwiVBlankIntrWait(void);

void InitSpriteList(struct SpriteList *list)
{
    int i;
    for (i = 0; i < 4; i++) {
        list->banks[i].resource = 0;
        list->banks[i].offset = 0;
    }
    list->bankCount = 0;
    list->size = 0;
    list->count = 0;
    list->matrixCount = 0;
}

void LoadSpriteResource(struct SpriteList *list, const void *resource)
{
    list->banks[list->bankCount].resource = resource;
    list->banks[list->bankCount].offset = list->size;
    if (list == &SpriteBuffers.main)
        LoadMainObjTiles(GetCellTileData(resource), list->size, GetCellTileSize(resource));
    else
        LoadSubObjTiles(GetCellTileData(resource), list->size, GetCellTileSize(resource));
    list->size += GetCellTileSize(resource);
    list->bankCount++;
}

void ResetSpriteLists(void)
{
    SpriteBuffers.sub.count = 0;
    SpriteBuffers.main.count = 0;
    SpriteBuffers.sub.matrixCount = 0;
    SpriteBuffers.main.matrixCount = 0;
    SpriteBuffers.ready = 0;
}

/* Four consecutive OAM records share one matrix. Convert 20.12 to 8.8. */
static inline void WriteOamMatrix(struct SpriteList *list, int i)
{
    ((OamGroup *)list->objects)[i][0].halves[3] = list->matrices[i].xx >> 4;
    ((OamGroup *)list->objects)[i][1].halves[3] = list->matrices[i].xy >> 4;
    ((OamGroup *)list->objects)[i][2].halves[3] = list->matrices[i].yx >> 4;
    ((OamGroup *)list->objects)[i][3].halves[3] = list->matrices[i].yy >> 4;
}

#ifdef COMPACT_256
void PrepareSpriteLists(void)
#else
void RefreshFirmwareUiRenderBuffers(void)
#endif
{
    int i;
    {
        volatile u32 hidden = 192;
        MIi_CpuClearFast(hidden, &SpriteBuffers.main.objects[SpriteBuffers.main.count],
                    (128 - SpriteBuffers.main.count) * sizeof(union Sprite));
    }
    {
        volatile u32 hidden = 192;
        MIi_CpuClearFast(hidden, &SpriteBuffers.sub.objects[SpriteBuffers.sub.count],
                    (128 - SpriteBuffers.sub.count) * sizeof(union Sprite));
    }

    for (i = 0; i < 32; i++) {
        WriteOamMatrix(&SpriteBuffers.main, i);
        WriteOamMatrix(&SpriteBuffers.sub, i);
    }
    CleanDataCacheRange(SpriteBuffers.main.objects, sizeof(SpriteBuffers.main.objects));
    CleanDataCacheRange(SpriteBuffers.sub.objects, sizeof(SpriteBuffers.sub.objects));
    SpriteBuffers.ready = 1;
#ifdef COMPACT_256
}

void RefreshFirmwareUiRenderBuffers(void)
{
    PrepareSpriteLists();
#endif
    Arm9SwiVBlankIntrWait();
}

void UploadSpriteLists(void)
{
    if (SpriteBuffers.ready) {
        LoadMainOam(SpriteBuffers.main.objects, 0, sizeof(SpriteBuffers.main.objects));
        LoadSubOam(SpriteBuffers.sub.objects, 0, sizeof(SpriteBuffers.sub.objects));
    }
}

struct SpriteList *GetMainSpriteList(void)
{
    return &SpriteBuffers.main;
}

struct SpriteList *GetSubSpriteList(void)
{
    return &SpriteBuffers.sub;
}

int DrawCellSprites(const void *resource, struct SpriteList *list, int x, int y,
                    int palette, int mode, int priority, int index)
{
    int count = GetCellPartCount(resource, index);
    const struct CellPart *part = GetCellParts(resource, index);
    int tileOffset, i;

    GetCellInfo(resource, index);
    tileOffset = 0;
    for (i = 0; i < list->bankCount; i++) {
        if (list->banks[i].resource == resource)
            tileOffset = list->banks[i].offset >> 7;
    }

    for (i = 0; i < count; i++, part++) {
        union Sprite *dst = &list->objects[list->count];
        *dst = part->sprite;
        dst->halves[2] = (dst->halves[2] & ~0x3ff) | (part->tile + tileOffset);
        dst->attr.x += x;
        dst->attr.y += y;
        if (palette >= 0)
            dst->attr.palette = palette;
        if (mode >= 0)
            dst->attr.mode = mode;
        if (priority >= 0)
            dst->attr.priority = priority;
        list->count++;
    }
    return 1;
}
