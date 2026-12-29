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

#ifdef EXTEND_8_LANGUAGES
#include "system_language.h"

extern struct Font SystemFonts[SYSTEM_FONT_COUNT];

static int HasGlyph(const struct Font *font, u16 code)
{
    return FindGlyph(font, code) != font->fallback;
}

/* Explicit layout fonts take priority over the menu language. / 同屏文本指定的字库优先于系统语言。 */
static const struct Font *SelectFont(const struct Font *font, u16 code)
{
    int small = font == &SystemFonts[1] || font == &SystemFonts[FONT_IQUE_SMALL];
    int chinese = font == &SystemFonts[FONT_IQUE] || font == &SystemFonts[FONT_IQUE_SMALL];
    const struct Font *native = &SystemFonts[small];
    const struct Font *zh = &SystemFonts[FONT_IQUE];
    int han = code >= 0x3400 && code <= 0x9fff;

    if (!chinese && font != native)
        return font;
    if (!chinese && SYSTEM_LANGUAGE != CHINESE) {
        if (code < 0x3000 || code > 0x9fff)
            return native;
        if (SYSTEM_LANGUAGE == JAPANESE || !han) {
            if (HasGlyph(native, code))
                return native;
            if (small && HasGlyph(SystemFonts, code))
                return SystemFonts;
        }
        /* 非中文界面保持原有的跨字库汉字回退顺序。 */
        if (han)
            small = 0;
    }

    /* Follow the iQue layout size, including Han characters in small labels.
     * 按神游原布局选字号，只有缺字时才切换到另一套字库。 */
    /* 两套神游字库都包含 ASCII，包括兼作缺字符号的 @。 */
    if ((code >= 0x20 && code < 0x80) || HasGlyph(&zh[small], code))
        return &zh[small];
    if (HasGlyph(&zh[!small], code))
        return &zh[!small];
    return native;
}

static int LineHeight(const struct Font *font, const u16 *text)
{
    if (font == &SystemFonts[1] || font == &SystemFonts[FONT_IQUE_SMALL]) {
        while (*text && *text != '\n') {
            const struct Font *face = SelectFont(font, *text);
            if (face->size.height > font->size.height)
                return face->size.height;
            text++;
        }
    }
    return font->size.height;
}
#else
#define LineHeight(font, text) ((font)->size.height)
#endif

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
#ifdef EXTEND_8_LANGUAGES
    font = SelectFont(font, code);
#endif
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
    const u16 *line = text;

    top = ResolveCellY(y, height);
    pen = left + LineAlignment(x, width);
    anchor = pen;

    MeasureLine(font, text, &lineWidth, dx);
    pen -= LineAlignment(x, lineWidth);
    while (*text) {
        if (*text == '\n') {
            MeasureLine(font, text + 1, &lineWidth, dx);
            pen = anchor - LineAlignment(x, lineWidth);
            top += LineHeight(font, line) + dy;
            line = text + 1;
        } else if (*text != '\r') {
        #ifdef EXTEND_8_LANGUAGES
            const struct Font *face = SelectFont(font, *text);
            u16 glyph = FindGlyph(face, *text);
            DrawGlyph(face, surface, pen - face->metrics[glyph].left, top, glyph, color);
            pen += dx + face->metrics[glyph].advance;
        #else
            u16 glyph = FindGlyph(font, *text);
            DrawGlyph(font, surface, pen - font->metrics[glyph].left, top, glyph, color);
            pen += dx + font->metrics[glyph].advance;
        #endif
        }
        text++;
    }
}

int GetGlyphAdvance(const struct Font *font, u16 code)
{
#ifdef EXTEND_8_LANGUAGES
    font = SelectFont(font, code);
#endif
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
    int height = LineHeight(font, text);
    while (*text) {
        if (*text == '\n')
            height += spacing + LineHeight(font, text + 1);
        text++;
    }
    return height;
}

int GetGlyphLeft(const struct Font *font, u16 code)
{
#ifdef EXTEND_8_LANGUAGES
    font = SelectFont(font, code);
#endif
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
