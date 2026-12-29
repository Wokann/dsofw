#include "graphics_load.h"
#include "ui_controls.h"
#include "messages.h"
#include "message_box.h"
#include "layout.h"

int AppendSprite(struct SpriteList *list, const union Sprite *sprite,
                 const struct SpriteMatrix *matrix)
{
    if (list->count == 127)
        return 0;
    if (matrix && list->matrixCount == 31)
        return 0;

    list->objects[list->count] = *sprite;
    list->objects[list->count].attr.matrix = matrix ? list->matrixCount : 0;
    if (matrix) {
        list->matrices[list->matrixCount] = *matrix;
        list->matrixCount++;
    }
    list->count++;
    return 1;
}

static int SpriteTileCount(int shape)
{
    switch (shape) {
    case OBJ_8x8: return 1;
    case OBJ_16x8:
    case OBJ_8x16: return 2;
    case OBJ_16x16:
    case OBJ_32x8:
    case OBJ_8x32: return 4;
    case OBJ_32x16:
    case OBJ_16x32: return 8;
    case OBJ_32x32: return 16;
    case OBJ_64x32:
    case OBJ_32x64: return 32;
    case OBJ_64x64: return 64;
    default: return 0;
    }
}

static int SpriteWidth(int shape)
{
    switch (shape) {
    case OBJ_8x8:
    case OBJ_8x16:
    case OBJ_8x32: return 8;
    case OBJ_16x16:
    case OBJ_16x8:
    case OBJ_16x32: return 16;
    case OBJ_32x32:
    case OBJ_32x8:
    case OBJ_32x16:
    case OBJ_32x64: return 32;
    case OBJ_64x64:
    case OBJ_64x32: return 64;
    default: return 0;
    }
}

void DrawMessageSprites(struct MessageBox *box, int x, int y, int priority, int mode)
{
    struct SpriteList *list;
    int stride, i;

    if (box->context->isMain)
        list = GetMainSpriteList();
    else
        list = GetSubSpriteList();

    /* Four 4bpp tiles per 128-byte OBJ unit. / 每个 OBJ 地址单位含四个 4bpp 图块。 */
    stride = SpriteTileCount(box->shape) / 4;
    for (i = 0; i < box->count; i++) {
        union Sprite sprite;
        int sx, sy, shape, tile, palette;

        palette = box->palette;
        tile = box->tile + stride * i;
        shape = box->shape;
        sy = box->y + y;
        sx = box->x + x + i * SpriteWidth(shape);
        sprite.words[0] = ((sx & 0x1ff) << 16) | (shape | ((sy & 0xff) | (mode << 10)));
        sprite.halves[2] = (palette << 12) | (tile | (priority << 10));
        AppendSprite(list, &sprite, 0);
    }
}
