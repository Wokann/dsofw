#include "nitro/mi.h"
#include "arm9/cache.h"
#include "font.h"
#include "graphics_load.h"

u16 SubTilemap[24][32];

void ClearSubTilemap(void)
{
    volatile u32 zero = 0;
    MIi_CpuClearFast(zero, SubTilemap, sizeof(SubTilemap));
    CleanDataCacheRange(SubTilemap, sizeof(SubTilemap));
}

void UploadSubTilemap(int layer)
{
    switch (layer) {
    case 1:
        LoadSubBg0Tilemap(SubTilemap, 0, sizeof(SubTilemap));
        break;
    case 2:
        LoadSubBg1Tilemap(SubTilemap, 0, sizeof(SubTilemap));
        break;
    case 4:
        LoadSubBg2Tilemap(SubTilemap, 0, sizeof(SubTilemap));
        break;
    case 8:
        LoadSubBg3Tilemap(SubTilemap, 0, sizeof(SubTilemap));
        break;
    }
}

u16 *GetSubTilemap(void)
{
    return &SubTilemap[0][0];
}

static void PlotLinePixel(struct TextSurface *surface, int x, int y, int color)
{
    int tileX = x >> 3;
    int tileY = y >> 3;
    int nibble = x & 3;
    int half = (x >> 2) & 1;
    int row = y & 7;
    int stride = surface->width * 16 / 8;
    u16 *tiles = surface->chars;
    if (x <= surface->width && y <= surface->height) {
        u16 *tile = tiles + (tileX * 16 + stride * tileY);
        u16 *pixels = &tile[half + row * 2];
        *pixels = (*pixels & ~(15 << (nibble * 4)))
                | (((unsigned char)color & 15) << (nibble * 4));
    }
}

static int AxisDistance(int a, int b)
{
    if (a > b)
        return a - b;
    return b - a;
}

void DrawSurfaceLine(struct TextSurface *surface, int x1, int y1, int x2, int y2, int color)
{
    int width, height;

    /* Step along the longer axis, excluding the last point.
     * 沿跨度较大的轴逐点绘制，终点不包含在内。 */
    if (AxisDistance(x1, x2) > AxisDistance(y1, y2)) {
        int step, i, offset;
        if (x1 > x2) {
            int t = x1;
            x1 = x2;
            x2 = t;
            t = y1;
            y1 = y2;
            y2 = t;
        }
        width = x2 - x1;
        step = ((y2 - y1) * 4096) / width;
        for (i = 0, offset = 0; i < width; i++, offset += step)
            PlotLinePixel(surface, x1 + i, y1 + (offset >> 12), color);
    } else {
        int step, i, offset;
        if (y1 > y2) {
            int t = x1;
            x1 = x2;
            x2 = t;
            t = y1;
            y1 = y2;
            y2 = t;
        }
        height = y2 - y1;
        step = ((x2 - x1) * 4096) / height;
        for (i = 0, offset = 0; i < height; i++, offset += step)
            PlotLinePixel(surface, x1 + (offset >> 12), y1 + i, color);
    }
}

void FillSurfaceRect(struct TextSurface *surface, int left, int top, int right, int bottom, int color)
{
    for (; top < bottom; top++)
        DrawSurfaceLine(surface, left, top, right, top, color);
}
