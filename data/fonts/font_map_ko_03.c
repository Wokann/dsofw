#include "text_data.h"

struct CharacterMap3Data {
    char magic[4];
    u16 version, glyphs;
    unsigned long rangesOffset, explicitOffset;
    u16 rangeCount;
    u16 ranges[6][2];
    u16 padding;
    u16 explicitCount, first;
    u16 codes[147];
};

const struct CharacterMap3Data CharacterMap3 = {
    "JNCM", 0x0102, 503,
    8, OFFSET(CharacterMap3Data, explicitCount) - 8,
    6,
    {
        { 0x0020, 0x007F },
        { 0x00BF, 0x00DD },
        { 0x00DF, 0x00FD },
        { 0x3041, 0x3093 },
        { 0x30A1, 0x30F6 },
        { 0xE000, 0xE01C },
    },
    0, 147, 356,
    UNITS16(
        "¡¢£¨©®°±´·Œœˆ˜‐―‘’‚“”„•…′″›※€™←↑→↓∞∴■□▲△"
        "▼▽◆◇○◎●★☆♪♭♯　、。々〈〉「」〒〔〕゛゜ゝゞ・ー下可土定性日月木水消火"
        "能設金가금기능니다닫드러레로를목선설성세수습요운워월을이일있정졌주지치컬택터토플"
        "해화{U+E028}！＆（）＋，－．／：；＝？［＼］＾＿｀｛｜｝～￣")
};
