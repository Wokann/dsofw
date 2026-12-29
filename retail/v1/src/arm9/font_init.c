#include "font.h"

struct CodeMap {
    char magic[4];
    u16 version, count;
    unsigned long offsets[2];
};

struct CodeList {
    u16 count, first;
    u16 codes[1];
};

struct RangeList {
    u16 count;
    struct CodeRange ranges[1];
};

#define MAP_BASE(map) ((const char *)(map) + OFFSET(CodeMap, offsets))

void InitFont(struct Font *font, const struct FontResource *resource, const struct CodeMap *map)
{
    const unsigned long *offsets;

    font->glyphCount = resource->count;
    font->size = resource->size;
    font->metrics = (const struct GlyphMetric *)(resource + 1);
    font->pixels = (const u16 *)(font->metrics + font->glyphCount);
    font->wordsPerGlyph = (font->size.width * font->size.height + 15) >> 4;
    font->fallback = 0;
    font->flag0 = 1;
    font->flag1 = 1;

    /* Map offsets are relative to the offset table, after the JNCM header.
     * 字符表偏移以 JNCM 头之后的偏移表为基准。 */
    offsets = map->offsets;
    font->codeCount = ((const struct CodeList *)(MAP_BASE(map) + offsets[1]))->count;
    font->codes = (const u16 *)(MAP_BASE(map) + OFFSET(CodeList, codes) + offsets[1]);
    font->rangeCount = ((const struct RangeList *)(MAP_BASE(map) + offsets[0]))->count;
    font->ranges = (const struct CodeRange *)(MAP_BASE(map) + OFFSET(RangeList, ranges) + offsets[0]);
}
