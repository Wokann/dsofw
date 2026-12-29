#include "font.h"

void InitTextSurface(struct TextSurface *surface, void *chars, int width, int height,
                     int mode, const struct Font *fonts)
{
    surface->chars = chars;
    surface->width = width;
    surface->height = height;
    surface->mode = mode;
    surface->fonts = fonts;
}

static int FindListedGlyph(u16 code, int low, int high, const u16 *codes, u16 base, u16 fallback)
{
    while (low <= high) {
        int mid = low + ((high - low) >> 1);
        if (codes[mid] > code)
            high = mid - 1;
        else if (codes[mid] < code)
            low = mid + 1;
        else
            return base + mid;
    }
    return fallback;
}

static int FindGlyph(const struct Font *font, u16 code)
{
    int base = 0;
    int i = 0;
    int count = font->rangeCount;
    /* Contiguous ranges precede the sorted list of individual codes.
     * 连续区间排在前面，零散字符按编码排序后接在后面。 */
    for (; i < count; i++) {
        const struct CodeRange *ranges = font->ranges;
        if (font->ranges[i].first <= code && code <= font->ranges[i].last)
            return base + code - ranges[i].first;
        base += font->ranges[i].last - font->ranges[i].first + 1;
    }
    return FindListedGlyph(code, 0, font->codeCount - 1, font->codes, base, font->fallback);
}

static void PlotTilePixel(struct TextSurface *surface, int x, int y, int color)
{
    int tileX = x >> 3;
    int tileY = y >> 3;
    int nibble = x & 3;
    int half = (x >> 2) & 1;
    int row = y & 7;
    int stride = (surface->width * 16) >> 3;
    u16 *tiles = surface->chars;
    if (x >= 0 && x < surface->width && y >= 0 && y < surface->height) {
        u16 *tile = tiles + (tileX * 16 + stride * tileY);
        int index = half + row * 2;
        u16 *pixels = &tile[index];
        *pixels = (*pixels & ~(15 << (nibble * 4)))
                | (((unsigned char)color & 15) << (nibble * 4));
    }
}

static void PlotGlyphPixel(struct TextSurface *surface, int x, int y, int color)
{
    if (surface->mode == 0)
        PlotTilePixel(surface, x, y, color);
}

static void DrawGlyph(const struct Font *font, struct TextSurface *surface, int x, int y,
                      u16 glyph, int color);

void DrawCharacter(const struct Font *font, struct TextSurface *surface, int x, int y,
                   u16 code, int color)
{
    DrawGlyph(font, surface, x, y, FindGlyph(font, code), color);
}

static void DrawGlyph(const struct Font *font, struct TextSurface *surface, int x, int y,
                      u16 glyph, int color)
{
    u16 bits = 0, bit = 0;
    struct GlyphSize size = font->size;
    const u16 *src = font->pixels + font->wordsPerGlyph * glyph;
    int row, col;

    /* A clear bit draws a pixel. Rows share the same bit stream.
     * 位值为零时落笔，换行时继续读取当前字。 */
    for (row = 0; row < size.height; row++) {
        for (col = 0; col < size.width; col++) {
            if (bit == 0)
                bits = *src;
            if (!(bits & 1))
                PlotGlyphPixel(surface, x + col, y + row, color);
            bits >>= 1;
            bit++;
            if (bit > 15) {
                bit = 0;
                src++;
            }
        }
    }
}

static int LineAlignment(struct CellAxis axis, int width)
{
    if (axis.align == 1)
        return (width + 1) / 2;
    if (axis.align == 2)
        return width;
    return 0;
}

static const u16 *MeasureLine(const struct Font *font, const u16 *text, int *width, int spacing);

void DrawMultilineText(const struct Font *font, struct TextSurface *surface, struct CellAxis x,
                    struct CellAxis y, int dx, int dy, const u16 *text, int color)
{
    int anchor, top, lineWidth, pen;
    int width = MeasureTextWidth(font, text, dx);
    int height = MeasureTextHeight(font, text, dy);
    int left = ResolveCellX(x, width);

    top = ResolveCellY(y, height);
    pen = left + LineAlignment(x, width);
    anchor = pen;

    MeasureLine(font, text, &lineWidth, dx);
    pen -= LineAlignment(x, lineWidth);
    while (*text) {
        if (*text == '\n') {
            MeasureLine(font, text + 1, &lineWidth, dx);
            pen = anchor - LineAlignment(x, lineWidth);
            top += font->size.height + dy;
        } else if (*text != '\r') {
            u16 glyph = FindGlyph(font, *text);
            DrawGlyph(font, surface, pen - font->metrics[glyph].left, top, glyph, color);
            pen += dx + font->metrics[glyph].advance;
        }
        text++;
    }
}

int GetGlyphAdvance(const struct Font *font, u16 code)
{
    return font->metrics[FindGlyph(font, code)].advance;
}

static const u16 *MeasureLine(const struct Font *font, const u16 *text, int *width, int spacing)
{
    int length = 0;
    while (*text) {
        if (*text == '\n') {
            if (width) {
                if (length > spacing)
                    length -= spacing;
                *width = length;
            }
            return text + 1;
        }
        if (*text != '\r')
            length += spacing + GetGlyphAdvance(font, *text);
        text++;
    }
    if (width) {
        if (length > spacing)
            length -= spacing;
        *width = length;
    }
    return 0;
}

int MeasureTextWidth(const struct Font *font, const u16 *text, int spacing)
{
    int longest = 0, width = 0;
    while (text) {
        text = MeasureLine(font, text, &width, spacing);
        if (longest < width)
            longest = width;
    }
    return longest;
}

int MeasureTextHeight(const struct Font *font, const u16 *text, int spacing)
{
    int height = font->size.height;
    while (*text) {
        if (*text == '\n')
            height += spacing + font->size.height;
        text++;
    }
    return height;
}

int GetGlyphLeft(const struct Font *font, u16 code)
{
    return font->metrics[FindGlyph(font, code)].left;
}

int SetFallbackGlyph(struct Font *font, u16 code)
{
    int glyph = FindGlyph(font, code);
    if (glyph != font->fallback) {
        font->fallback = glyph;
        return 1;
    }
    return 0;
}
