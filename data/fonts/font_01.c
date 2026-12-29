#include "font_resources.h"

/* Glyph metrics are { left, advance }. / 字形度量依次为左边距和前进宽度。 */

const struct FontData1 FontResource1 = {
    { "JNFR", 0x0102, 26, { 7, 8 } },
    {
        { 3, 1 }, { 1, 6 }, { 0, 7 }, { 0, 6 }, { 0, 5 }, { 1, 4 }, { 1, 5 }, { 1, 5 },
        { 2, 3 }, { 0, 6 }, { 1, 4 }, { 1, 4 }, { 1, 5 }, { 2, 4 }, { 1, 5 }, { 1, 5 },
        { 2, 4 }, { 1, 4 }, { 1, 4 }, { 0, 6 }, { 0, 6 }, { 0, 6 }, { 1, 4 }, { 1, 5 },
        { 1, 4 }, { 0, 6 },
    },
    {
#include "font_01.1bpp.inc"
    },
};

