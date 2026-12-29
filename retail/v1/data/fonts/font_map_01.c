#include "text_data.h"

struct CharacterMap1Data {
    char magic[4];
    u16 version, glyphs;
    unsigned long rangesOffset, explicitOffset;
    u16 rangeCount;
    u16 padding;
    u16 explicitCount, first;
    u16 codes[26];
};

const struct CharacterMap1Data CharacterMap1 = {
    "JNCM", 0x0102, 26,
    8, OFFSET(CharacterMap1Data, explicitCount) - 8,
    0,
    0, 26, 0,
    UNITS16(
        " @　あいうかがくけこしせぜそたつづとなみめょよりん")
};
