#ifndef TEXT_DATA_H
#define TEXT_DATA_H

#include "types.h"
#include "layout.h"

#ifdef EXTEND_8_LANGUAGES
/* Fixed faces for multilingual screens. / 多语同屏时按文本指定字库。 */
enum { FONT_NATIVE = 4, FONT_NATIVE_SMALL, FONT_IQUE, FONT_IQUE_SMALL, SYSTEM_FONT_COUNT };
#endif

struct TextStyle {
    unsigned short color : 8;
    unsigned short bank : 4;
    unsigned short font : 4;
};

struct TextEntry {
    struct CellAxis x, y;
    signed char dx, dy;
    struct TextStyle style;
    unsigned long offset;
};

#define STYLE(font, bank, color) { (color), (bank), (font) }
#define LENGTH(text) (sizeof(text) / sizeof(u16))

struct Font;

struct TextSurface {
    void *chars;
    unsigned short width, height, mode;
    const struct Font *fonts;
};

const struct TextEntry *GetTextEntry(const void *layout, int index);
void DrawTextSurface(struct TextSurface *surface, const void *layout);

#endif
