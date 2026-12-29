#include "nitro/mi.h"
#include "dma.h"
#include "bg_control.h"
#include "graphics_load.h"

#if FW_REGION == INTL && FW_INTL_VERSION < 3
    extern unsigned char SpriteVramBase[], SubSpriteVramBase[];
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    #define SpriteVramBase ((unsigned char *)0x06400000)
    #define SubSpriteVramBase ((unsigned char *)0x06600000)
#endif
extern u32 GraphicsDmaChannel;

/* V3 always uses DMA. Earlier revisions can fall back to CPU copies.
 * V3 固定使用 DMA，早期版本允许改用 CPU 复制。 */
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    #define USE_DMA (GraphicsDmaChannel != ~0UL)
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    #define USE_DMA 1
#endif

static inline void Copy16(const void *src, unsigned char *dst, u32 offset, u32 size)
{
    if (USE_DMA)
        DmaCopy16(GraphicsDmaChannel, src, dst + offset, size);
    else
        MIi_CpuCopy16(src, dst + offset, size);
}

static inline void Copy32(const void *src, unsigned char *dst, u32 offset, u32 size)
{
    if (USE_DMA)
        DmaCopy32(GraphicsDmaChannel, src, dst + offset, size);
    else
        MIi_CpuCopy32(src, dst + offset, size);
}

void LoadMainBgPalette(const void *src, u32 offset, u32 size)
{
    Copy16(src, (unsigned char *)0x05000000, offset, size);
}

void LoadSubBgPalette(const void *src, u32 offset, u32 size)
{
    Copy16(src, (unsigned char *)0x05000400, offset, size);
}

void LoadMainObjPalette(const void *src, u32 offset, u32 size)
{
    Copy16(src, (unsigned char *)0x05000200, offset, size);
}

void LoadSubObjPalette(const void *src, u32 offset, u32 size)
{
    Copy16(src, (unsigned char *)0x05000600, offset, size);
}

void LoadMainOam(const void *src, u32 offset, u32 size)
{
    Copy32(src, (unsigned char *)0x07000000, offset, size);
}

void LoadSubOam(const void *src, u32 offset, u32 size)
{
    Copy32(src, (unsigned char *)0x07000400, offset, size);
}

void LoadMainObjTiles(const void *src, u32 offset, u32 size)
{
    unsigned char *dst = SpriteVramBase;

    if (USE_DMA)
        DmaCopy32(GraphicsDmaChannel, src, dst + offset, size);
    else
        MIi_CpuCopy32(src, dst + offset, size);
}

void LoadSubObjTiles(const void *src, u32 offset, u32 size)
{
    unsigned char *dst = SubSpriteVramBase;

    if (USE_DMA)
        DmaCopy32(GraphicsDmaChannel, src, dst + offset, size);
    else
        MIi_CpuCopy32(src, dst + offset, size);
}

void LoadMainBg0Tilemap(const void *src, u32 offset, u32 size)
{
    Copy16(src, GetMainBg0TilemapBase(), offset, size);
}

void LoadSubBg0Tilemap(const void *src, u32 offset, u32 size)
{
    Copy16(src, GetSubBg0TilemapBase(), offset, size);
}

void LoadMainBg1Tilemap(const void *src, u32 offset, u32 size)
{
    Copy16(src, GetMainBg1TilemapBase(), offset, size);
}

void LoadSubBg1Tilemap(const void *src, u32 offset, u32 size)
{
    Copy16(src, GetSubBg1TilemapBase(), offset, size);
}

void LoadMainBg2Tilemap(const void *src, u32 offset, u32 size)
{
    Copy16(src, ResolveMainBg2TilemapAddress(), offset, size);
}

void LoadSubBg2Tilemap(const void *src, u32 offset, u32 size)
{
    Copy16(src, ResolveSubBg2TilemapAddress(), offset, size);
}

void LoadMainBg3Tilemap(const void *src, u32 offset, u32 size)
{
    Copy16(src, ResolveMainBg3TilemapAddress(), offset, size);
}

void LoadSubBg3Tilemap(const void *src, u32 offset, u32 size)
{
    Copy16(src, ResolveSubBg3TilemapAddress(), offset, size);
}

void LoadMainBg0Tiles(const void *src, u32 offset, u32 size)
{
    Copy32(src, GetMainBg0CharacterBase(), offset, size);
}

void LoadSubBg0Tiles(const void *src, u32 offset, u32 size)
{
    Copy32(src, GetSubBg0CharacterBase(), offset, size);
}

void LoadMainBg1Tiles(const void *src, u32 offset, u32 size)
{
    Copy32(src, GetMainBg1CharacterBase(), offset, size);
}

void LoadSubBg1Tiles(const void *src, u32 offset, u32 size)
{
    Copy32(src, GetSubBg1CharacterBase(), offset, size);
}

void LoadMainBg2Tiles(const void *src, u32 offset, u32 size)
{
    Copy32(src, TryGetMainBg2CharacterBase(), offset, size);
}

void LoadSubBg2Tiles(const void *src, u32 offset, u32 size)
{
    Copy32(src, TryGetSubBg2CharacterBase(), offset, size);
}

void LoadMainBg3Tiles(const void *src, u32 offset, u32 size)
{
    Copy32(src, TryGetMainBg3CharacterBase(), offset, size);
}

void LoadSubBg3Tiles(const void *src, u32 offset, u32 size)
{
    Copy32(src, TryGetSubBg3CharacterBase(), offset, size);
}
