#include "graphics_load.h"
#include "ui_controls.h"
#include "messages.h"
#include "message_box.h"
#include "layout.h"

int DrawCellSprites(const void *resource, struct SpriteList *list, int x, int y,
                    int palette, int mode, int priority, int index);

int DrawLayoutCell(const void *resource, const void *layout, struct SpriteList *list,
                   int index, int x, int y, int palette, int mode, int priority)
{
    const struct CellEntry *entry = &((const struct CellLayout *)layout)->entries[index];
    const struct CellInfo *cell = GetCellInfo(resource, entry->cell);
    x += ResolveCellX(entry->x, cell->width);
    y += ResolveCellY(entry->y, cell->height);
    return DrawCellSprites(resource, list, x, y, palette, mode, priority, entry->cell);
}

int DrawLayout(const void *resource, const void *layout, struct SpriteList *list,
               int x, int y, int palette, int mode, int priority)
{
    int count = ((const struct CellLayout *)layout)->count;
    int i;
    for (i = 0; i < count; i++) {
        if (!DrawLayoutCell(resource, layout, list, i, x, y, palette, mode, priority))
            return 0;
    }
    return 1;
}


int DrawFixedCell(struct SpriteList *list, const void *resource, const void *layout, int index)
{
    return DrawLayoutCell(resource, layout, list, index, 0, 0, -1, -1, -1);
}

int DrawCell(struct SpriteList *list, const void *resource, const void *layout,
             int index, int x, int y)
{
    return DrawLayoutCell(resource, layout, list, index, x, y, -1, -1, -1);
}

int DrawFixedCellPalette(struct SpriteList *list, const void *resource,
                         const void *layout, int index, int palette)
{
    return DrawLayoutCell(resource, layout, list, index, 0, 0, palette, -1, -1);
}

int DrawCellPalette(struct SpriteList *list, const void *resource,
                    const void *layout, int index, int x, int y, int palette)
{
    return DrawLayoutCell(resource, layout, list, index, x, y, palette, -1, -1);
}

int DrawLayoutMode(struct SpriteList *list, const void *resource, const void *layout, int mode)
{
    return DrawLayout(resource, layout, list, 0, 0, -1, mode, -1);
}

int DrawFixedCellMode(struct SpriteList *list, const void *resource,
                      const void *layout, int index, int mode)
{
    return DrawLayoutCell(resource, layout, list, index, 0, 0, -1, mode, -1);
}

int DrawBlendedCell(struct SpriteList *list, const void *resource,
                    const void *layout, int index, int x, int y, int mode)
{
    return DrawLayoutCell(resource, layout, list, index, x, y, -1, mode, -1);
}

int DrawCellPaletteMode(struct SpriteList *list, const void *resource,
                        const void *layout, int index, int x, int y, int palette, int mode)
{
    return DrawLayoutCell(resource, layout, list, index, x, y, palette, mode, -1);
}

int DrawFixedCellPriority(struct SpriteList *list, const void *resource,
                          const void *layout, int index, int priority)
{
    return DrawLayoutCell(resource, layout, list, index, 0, 0, -1, -1, priority);
}

int DrawCellPriority(struct SpriteList *list, const void *resource,
                     const void *layout, int index, int x, int y, int priority)
{
    return DrawLayoutCell(resource, layout, list, index, x, y, -1, -1, priority);
}

int DrawFixedCellPalettePriority(struct SpriteList *list, const void *resource,
                                 const void *layout, int index, int palette, int priority)
{
    return DrawLayoutCell(resource, layout, list, index, 0, 0, palette, -1, priority);
}

int DrawCellPalettePriority(struct SpriteList *list, const void *resource,
                            const void *layout, int index, int x, int y, int palette, int priority)
{
    return DrawLayoutCell(resource, layout, list, index, x, y, palette, -1, priority);
}

int DrawCellModePriority(struct SpriteList *list, const void *resource,
                         const void *layout, int index, int x, int y, int mode, int priority)
{
    return DrawLayoutCell(resource, layout, list, index, x, y, -1, mode, priority);
}

int DrawCellEx(struct SpriteList *list, const void *resource, const void *layout,
               int index, int x, int y, int palette, int mode, int priority)
{
    return DrawLayoutCell(resource, layout, list, index, x, y, palette, mode, priority);
}
