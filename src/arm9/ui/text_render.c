#include "nitro/mi.h"
#include "arm9/cache.h"
#include "font.h"
#include "sprite.h"
#include "graphics_load.h"
#include "messages.h"
#include "message_box.h"

static void GetSpriteSize(int shape, int *width, int *height);

static void UploadMessageTiles(struct MessageBox *box)
{
    int offset = (box->tile - box->context->first) * 128;
    int dest = box->tile * 128;
    int width, height, bytes;

    GetSpriteSize(box->shape, &width, &height);
    /* Four-bit pixels occupy half a byte each. / 每个 4 位像素占半字节。 */
    bytes = box->count * (width * height) / 2;
    CleanDataCacheRange(box->context->tiles + offset, bytes);
    if (box->context->isMain)
        LoadMainObjTiles(box->context->tiles + offset, dest, bytes);
    else
        LoadSubObjTiles(box->context->tiles + offset, dest, bytes);
    box->uploaded = 1;
}

void UploadTextTiles(struct TextContext *context)
{
    struct MessageBox *box = 0;
    while ((box = NextListItem(&context->list, box)) != 0) {
        if (!box->uploaded)
            UploadMessageTiles(box);
    }
}

static void GetSpriteSize(int shape, int *width, int *height)
{
    int w, h;
    switch (shape) {
    case OBJ_8x8:   w = 8;  h = 8;  break;
    case OBJ_16x16: w = 16; h = 16; break;
    case OBJ_32x32: w = 32; h = 32; break;
    case OBJ_64x64: w = 64; h = 64; break;
    case OBJ_16x8:  w = 16; h = 8;  break;
    case OBJ_32x8:  w = 32; h = 8;  break;
    case OBJ_32x16: w = 32; h = 16; break;
    case OBJ_64x32: w = 64; h = 32; break;
    case OBJ_8x16:  w = 8;  h = 16; break;
    case OBJ_8x32:  w = 8;  h = 32; break;
    case OBJ_16x32: w = 16; h = 32; break;
    case OBJ_32x64: w = 32; h = 64; break;
    }
    *width = w;
    *height = h;
}

static int ChooseTextSprite(int width, int height)
{
    int cols = (width - 1) / 8 + 1;
    int rows = (height - 1) / 8 + 1;
    int shape;

    if (cols <= 2) {
        if (rows <= 2)
            shape = OBJ_16x16;
        else
            shape = OBJ_32x32;
    } else if (cols <= 4) {
        if (rows <= 2)
            shape = OBJ_32x16;
        else if (rows <= 4)
            shape = OBJ_32x32;
        else
            shape = OBJ_64x64;
    } else {
        if (rows <= 2)
            shape = OBJ_32x16;
        else if (rows <= 4)
            shape = OBJ_64x32;
        else
            shape = OBJ_64x64;
    }
    return shape;
}

static void MeasureMessage(const void *layout, int index, int *x, int *y,
                           int *width, int *height, const u16 *text)
{
    const struct TextEntry *entry = GetTextEntry(layout, index);
    *width = MeasureTextWidth(&GetSystemFonts()[entry->style.font], text, entry->dx);
    *height = MeasureTextHeight(&GetSystemFonts()[entry->style.font], text, entry->dy);
    *x = ResolveCellX(entry->x, *width);
    *y = ResolveCellY(entry->y, *height);
}

static int RenderTextSprite(struct TextContext *context, const void *layout, int index,
                            int x, int y, int width, int height, int tile, int left, int top,
                            const u16 *text, int color)
{
    struct TextSurface surface;
    int tiles = (width / 8) * (height / 8);
    int offset = (tile - context->first) * 128;
    const struct Font *fonts = GetSystemFonts();
    const struct TextEntry *entry = GetTextEntry(layout, index);
    struct CellAxis axis[2];
    {
        volatile u32 zero = 0;
        MIi_CpuClearFast(zero, context->tiles + offset, width * height / 2);
    }
    InitTextSurface(&surface, context->tiles + offset, (u16)width, (u16)height, 0, fonts);
    entry = GetTextEntry(layout, index);
    /* Rebase the line on this sprite, keeping its alignment bits.
     * 按当前精灵的起点平移文字坐标，保留对齐位。 */
    axis[0] = entry->x;
    axis[0].position -= left + x;
    axis[1] = entry->y;
    axis[1].position -= top + y;
    DrawMultilineText(&fonts[entry->style.font], &surface, axis[0], axis[1], entry->dx, entry->dy,
                      text, color == -1 ? entry->style.color : color);
    return tiles / 4;
}

void RenderLayoutText(struct TextContext *context, struct MessageBox *box, const void *layout,
                      unsigned index, int id, const u16 *overrideText, int init, int color)
{
    int spriteWidth, spriteHeight;
    int x, y, width, height;
    u16 empty[2] = { EmptyMessageText[0], EmptyMessageText[1] };
    int tile, i;
    const u16 *text;

    if (id == 0xffff) {
        u32 offset = GetTextEntry(layout, index)->offset;
        if (offset)
            text = (const u16 *)((const char *)layout + offset);
        else
            text = empty;
    } else {
        text = GetMessage(id);
        if (!*text)
            text = empty;
    }
    if (overrideText)
        text = overrideText;

    MeasureMessage(layout, index, &x, &y, &width, &height, text);
    box->context = context;
    box->layout = layout;
    box->message = id;
    box->entry = index;
    box->uploaded = 0;
    box->palette = GetTextEntry(layout, index)->style.bank;
    box->x = x;
    box->y = y;
    box->width = width;
    box->height = height;
    /* Only the first draw reserves space. / 只在首次绘制时分配图块。 */
    if (init) {
        AppendListItem(&context->list, box);
        box->tile = context->next;
        box->shape = ChooseTextSprite(width, height);
        GetSpriteSize(box->shape, &spriteWidth, &spriteHeight);
        box->count = (width - 1) / spriteWidth + 1;
    } else {
        GetSpriteSize(box->shape, &spriteWidth, &spriteHeight);
    }
    tile = box->tile;
    for (i = 0; i < box->count; i++) {
        tile += RenderTextSprite(context, layout, index, spriteWidth * i, 0, spriteWidth, spriteHeight,
                                 tile, x, y, text, color);
    }
    if (init)
        context->next = tile;
}
