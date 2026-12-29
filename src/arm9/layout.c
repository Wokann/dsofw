#include "layout.h"
#include "sprite.h"
#include "font.h"
#include "layout_checks.h"

CHECK_SIZE(CellAxis, 2);
CHECK_SIZE(CellEntry, 8);
CHECK_SIZE(ButtonBounds, 6);
CHECK_OFFSET(CellLayout, entries, 8);

struct ButtonLayout {
    char magic[4];
    unsigned short reserved, count;
    struct ButtonBounds entries[1];
};

struct TextLayout {
    char magic[4];
    unsigned short reserved, count;
    struct TextEntry entries[1];
};

int GetButtonCount(const void *layout)
{
    return ((const struct ButtonLayout *)layout)->count;
}

struct ButtonBounds *GetButtonBounds(void *layout, int index)
{
    struct ButtonBounds *buttons = ((struct ButtonLayout *)layout)->entries;
    if (index < 0 || index >= GetButtonCount(layout))
        return 0;
    return &buttons[index];
}

int HitTestButtons(const void *layout, int x, int y)
{
    int i;
    const struct ButtonBounds *button = ((const struct ButtonLayout *)layout)->entries;
    for (i = 0; i < GetButtonCount(layout); i++, button++) {
        int left = ResolveCellX(button->x, button->width);
        int top = ResolveCellY(button->y, button->height);
        int right = left + button->width;
        int bottom = top + button->height;
        if (left <= x && x <= right && top <= y && y <= bottom)
            return i;
    }
    return -1;
}

int GetCellPartCount(const void *resource, int index)
{
    const struct CellResource *header = resource;
    const struct CellInfo *cells = (const struct CellInfo *)((const char *)resource + header->cells);
    return cells[index].count;
}

const struct CellPart *GetCellParts(const void *resource, int index)
{
    const struct CellResource *header = resource;
    const struct CellPart *parts = (const struct CellPart *)((const char *)resource + header->parts);
    const struct CellInfo *cells = (const struct CellInfo *)((const char *)resource + header->cells);
    return &parts[cells[index].first];
}

const void *GetCellTileData(const void *resource)
{
    const struct CellResource *header = resource;
    return (const char *)resource + header->tiles;
}

unsigned long GetCellTileSize(const void *resource)
{
    return ((const struct CellResource *)resource)->size;
}

const struct CellInfo *GetCellInfo(const void *resource, int index)
{
    const struct CellResource *header = resource;
    const struct CellInfo *cells = (const struct CellInfo *)((const char *)resource + header->cells);
    return &cells[index];
}

const struct TextEntry *GetTextEntry(const void *layout, int index)
{
    int count = ((const struct TextLayout *)layout)->count;
    const struct TextEntry *entries = ((const struct TextLayout *)layout)->entries;
    if (index < 0 || index >= count)
        return 0;
    return &entries[index];
}

void DrawTextEntry(struct TextSurface *surface, const struct TextEntry *entry, const u16 *text);

void DrawTextSurface(struct TextSurface *surface, const void *layout)
{
    int count = ((const struct TextLayout *)layout)->count;
    int i;
    const struct TextEntry *entry = ((const struct TextLayout *)layout)->entries;
    for (i = 0; i < count; entry++, i++) {
        if (entry->offset)
            DrawTextEntry(surface, entry, (const u16 *)((const char *)layout + entry->offset));
    }
}

void DrawTextEntry(struct TextSurface *surface, const struct TextEntry *entry, const u16 *text)
{
    DrawMultilineText(&surface->fonts[entry->style.font], surface,
                   entry->x, entry->y, entry->dx, entry->dy, text, entry->style.color);
}

int ResolveCellX(struct CellAxis axis, int width)
{
    int x = axis.position;
    switch (axis.origin) {
    case 1:
        x -= (width + 1) / 2;
        break;
    case 2:
        x -= width;
        break;
    }
    return x;
}

int ResolveCellY(struct CellAxis axis, int height)
{
    int y = axis.position;
    switch (axis.origin) {
    case 1:
        y -= (height + 1) / 2;
        break;
    case 2:
        y -= height;
        break;
    }
    return y;
}
