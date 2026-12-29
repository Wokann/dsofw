#ifndef FONT_RESOURCES_H
#define FONT_RESOURCES_H

#include "font.h"

/* JNFR stores each glyph in whole 16-bit words. / 每个字形单独补齐到半字。 */
#define FONT_DATA(id, count, width, height) \
    struct FontData##id { \
        struct FontResource header; \
        struct GlyphMetric metrics[count]; \
        unsigned char pixels[(count) * 2 * (((width) * (height) + 15) / 16)]; \
        unsigned : 0; \
    }; \
    extern const struct FontData##id FontResource##id

#if FW_REGION == INTL || FW_REGION == IQUE
    FONT_DATA(0, 59, 11, 15);
#elif FW_REGION == KOR
    FONT_DATA(0, 71, 14, 15);
#endif
FONT_DATA(1, 26, 7, 8);
#if FW_REGION == INTL
    FONT_DATA(2, 580, 9, 12);
    FONT_DATA(3, 464, 7, 8);
#elif FW_REGION == IQUE
    FONT_DATA(2, 7226, 11, 12);
    FONT_DATA(3, 680, 9, 9);
#elif FW_REGION == KOR
    FONT_DATA(2, 2930, 11, 12);
    FONT_DATA(3, 503, 9, 9);
#endif

#ifdef EXTEND_8_LANGUAGES
    FONT_DATA(Zh2, 7226, 11, 12);
    FONT_DATA(Zh3, 680, 9, 9);
#endif

#undef FONT_DATA
#endif
