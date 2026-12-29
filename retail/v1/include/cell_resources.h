#ifndef CELL_RESOURCES_H
#define CELL_RESOURCES_H

#include "layout.h"
#include "sprite.h"

/* JNCD offsets are relative to the start of the bank. / 目录偏移以资源组起点为基准。 */
#define CELL_HEADER(type) { \
    "JNCD", 0x0101, sizeof(((struct type *)0)->cells) / sizeof(struct CellInfo), \
    OFFSET(type, cells), OFFSET(type, parts), OFFSET(type, tiles), \
    sizeof(((struct type *)0)->tiles), 2 \
}

enum { FLIP_NONE = 0, FLIP_X = 8, FLIP_Y = 16, FLIP_XY = 24 };

/* Non-affine OBJ flips share the matrix field. Blocks are complete 128-byte units.
 * 普通精灵用矩阵索引位表示翻转。末字段只计完整的 128 字节块。 */
#define PART(shape, x, y, flip, palette, tile, blocks) \
    { { { y, 0, ((unsigned)(shape) >> 14) & 3, x, flip, (unsigned)(shape) >> 30, \
          0, 0, palette, 0 } }, tile, blocks }

#endif
