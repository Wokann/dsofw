#include "text_data.h"

struct CharacterMap0Data {
    char magic[4];
    u16 version, glyphs;
    unsigned long rangesOffset, explicitOffset;
    u16 rangeCount;
    u16 ranges[2][2];
    u16 padding;
    u16 explicitCount, first;
    u16 codes[53];
};

const struct CharacterMap0Data CharacterMap0 = {
    "JNCM", 0x0102, 71,
    8, OFFSET(CharacterMap0Data, explicitCount) - 8,
    2,
    {
        { 0x0040, 0x0049 },
        { 0xE020, 0xE027 },
    },
    0, 53, 18,
    UNITS16(
        " -.LMNOPRSTUVWYZabceinorstuy–　たとにのめ健全告安康"
        "警강건경고과안여위을전하－")
};
