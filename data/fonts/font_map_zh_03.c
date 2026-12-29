#if FW_REGION == IQUE || defined(EXTEND_8_LANGUAGES)
#include "text_data.h"

#ifdef EXTEND_8_LANGUAGES
    #define CharacterMap3 CharacterMapZh3
#endif

struct CharacterMap3Data {
    char magic[4];
    u16 version, glyphs;
    unsigned long rangesOffset, explicitOffset;
    u16 rangeCount;
    u16 ranges[6][2];
    u16 padding;
    u16 explicitCount, first;
    u16 codes[324];
};

const struct CharacterMap3Data CharacterMap3 = {
    "JNCM", 0x0102, 680,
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
    0, 324, 356,
    UNITS16(
        "¡¢£¨©®°±´·Œœˆ˜‐―‘’‚“”„•…′″›※€™←↑→↓∞∴■□▲△"
        "▼▽◆◇○◎●★☆♪♭♯　、。々〈〉「」〒〔〕゛゜ゝゞ・ー一三上下与丢个中为之乐"
        "书了二五人今仔他以任位余使保信先入全六关其写准出击分删利到前剩功加务动单卡即参取"
        "可名吗否启告周和喜四回图土在均复大天失如始存安完定室寻将小屏展已希幕年开式当德心"
        "必快性恢息您想意戏成或户所手打扩找择按插摸改效数文新方无日时明是昵晶更月有望期木"
        "本机果标校模正此毕水法测涂消液游源满火点爱牙现班生用电画的确称移立笔系细经统继续"
        "置者聊能自色节英菜行西要触言設警认讯记设试语误说请调转轻载输达过返这进退选通里重"
        "量金钟错键闭间闹阅限除震面音项须颜鸦默{U+E028}！＆（）＋，－．／：；＝？［＼］＾＿｀｛"
        "｜｝～￣")
};
#endif
