#ifndef FONT_H
#define FONT_H

#include "text_data.h"

struct GlyphSize {
    unsigned short width : 5;
    unsigned short height : 5;
    unsigned short : 6;
};

struct GlyphMetric {
    unsigned char left, advance;
};

struct CodeRange {
    u16 first, last;
};

struct Font {
    const u16 *pixels;
    const u16 *codes;
    const struct CodeRange *ranges;
    const struct GlyphMetric *metrics;
    u16 glyphCount, fallback;
    short wordsPerGlyph;
    struct GlyphSize size;
    u16 codeCount, rangeCount;
    unsigned int flag0 : 1;
    unsigned int flag1 : 1;
};

struct FontResource {
    char magic[4];
    u16 version, count;
    struct GlyphSize size;
};

struct CodeMap;

void InitFont(struct Font *font, const struct FontResource *resource, const struct CodeMap *map);
int SetFallbackGlyph(struct Font *font, u16 code);
int GetGlyphLeft(const struct Font *font, u16 code);
int GetGlyphAdvance(const struct Font *font, u16 code);
int MeasureTextWidth(const struct Font *font, const u16 *text, int spacing);
int MeasureTextHeight(const struct Font *font, const u16 *text, int spacing);

void InitTextSurface(struct TextSurface *surface, void *chars, int width, int height,
                     int mode, const struct Font *fonts);
void DrawCharacter(const struct Font *font, struct TextSurface *surface, int x, int y,
                   u16 code, int color);
void DrawMultilineText(const struct Font *font, struct TextSurface *surface, struct CellAxis x,
                       struct CellAxis y, int dx, int dy, const u16 *text, int color);
const struct Font *GetDefaultFont(void);
const struct Font *GetSmallFont(void);
const struct Font *GetSystemFonts(void);
void InitSystemFonts(void);

#endif
