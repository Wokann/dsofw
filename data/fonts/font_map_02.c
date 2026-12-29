#include "text_data.h"

struct CharacterMap2Data {
    char magic[4];
    u16 version, glyphs;
    unsigned long rangesOffset, explicitOffset;
    u16 rangeCount;
    u16 ranges[8][2];
    u16 padding;
    u16 explicitCount, first;
    u16 codes[210];
};

const struct CharacterMap2Data CharacterMap2 = {
    "JNCM", 0x0102, 580,
    8, OFFSET(CharacterMap2Data, explicitCount) - 8,
    8,
    {
        { 0x0020, 0x007F },
        { 0x00BF, 0x00DD },
        { 0x00DF, 0x00FD },
        { 0x3041, 0x3093 },
        { 0x30A1, 0x30F6 },
        { 0xE000, 0xE01C },
        { 0xE028, 0xE02E },
        { 0xE030, 0xE036 },
    },
    0, 210, 370,
    UNITS16(
        "¡¢£¨©®°±´·Œœˆ˜‐―‘’‚“”„•…′″›※€™←↑→↓∞∴■□▲△"
        "▼▽◆◇○◎●★☆♪♭♯　、。々〈〉「」〒〔〕゛゜ゝゞ・ー一上下了今他付以位体何"
        "使保信健入全内分切初刻前力加動去参取合名員在報外大好始存安完定室容差年度康後必応"
        "情態扱択押振探整方日明時書月本機正残決法消源状現生用画発登確示移終経続置能自色行"
        "表補要見解言設認誕語説読調起退通遊過選録開間除電面鳴！＆（）＋，－．／：；＝？［"
        "＼］＾＿｀｛｜｝～￣")
};
