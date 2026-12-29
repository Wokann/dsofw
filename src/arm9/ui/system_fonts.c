#include "font_resources.h"
#include "messages.h"

#ifdef EXTEND_8_LANGUAGES
struct Font SystemFonts[SYSTEM_FONT_COUNT];
extern const struct CodeMap CharacterMapZh2, CharacterMapZh3;
#else
struct Font SystemFonts[4];
#endif
extern const struct CodeMap CharacterMap0, CharacterMap1, CharacterMap2, CharacterMap3;

void InitSystemFonts(void)
{
    int i;
    InitFont(&SystemFonts[0], &FontResource2.header, &CharacterMap2);
    InitFont(&SystemFonts[1], &FontResource3.header, &CharacterMap3);
    InitFont(&SystemFonts[2], &FontResource1.header, &CharacterMap1);
    InitFont(&SystemFonts[3], &FontResource0.header, &CharacterMap0);
#ifdef EXTEND_8_LANGUAGES
    SystemFonts[FONT_NATIVE] = SystemFonts[0];
    SystemFonts[FONT_NATIVE_SMALL] = SystemFonts[1];
    InitFont(&SystemFonts[FONT_IQUE], &FontResourceZh2.header, &CharacterMapZh2);
    InitFont(&SystemFonts[FONT_IQUE_SMALL], &FontResourceZh3.header, &CharacterMapZh3);
#endif
    i = 0;
    while (i < sizeof(SystemFonts) / sizeof(SystemFonts[0])) {
        SetFallbackGlyph(&SystemFonts[i], FallbackCharacter[0]);
        i++;
    }
}

const struct Font *GetSystemFonts(void)
{
    return SystemFonts;
}

const struct Font *GetDefaultFont(void)
{
    return &SystemFonts[0];
}

const struct Font *GetSmallFont(void)
{
    return &SystemFonts[1];
}
