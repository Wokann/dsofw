#include "system_language.h"
#include "boot_menu.h"

/* The table order affects the linked layout. / 各机型的表声明顺序影响链接布局。 */
#if FW_REGION == INTL
    const short EnglishFallback[6] = { ENGLISH, FRENCH, SPANISH, GERMAN, ITALIAN, JAPANESE };
    #if defined(NTR)
        const short OtherFallback[6] = { ENGLISH, GERMAN, FRENCH, SPANISH, ITALIAN, JAPANESE };
        const short JapaneseFallback[6] = { JAPANESE, ENGLISH, GERMAN, FRENCH, SPANISH, ITALIAN };
    #elif defined(USG)
        const short JapaneseFallback[6] = { JAPANESE, ENGLISH, GERMAN, FRENCH, SPANISH, ITALIAN };
        const short OtherFallback[6] = { ENGLISH, GERMAN, FRENCH, SPANISH, ITALIAN, JAPANESE };
    #endif

#elif FW_REGION == IQUE
    #if defined(NTR)
        const short OtherFallback[7] __attribute__((aligned(4))) = {
            ENGLISH, GERMAN, FRENCH, SPANISH, ITALIAN, JAPANESE, CHINESE
        };
        const short JapaneseFallback[7] __attribute__((aligned(4))) = {
            JAPANESE, ENGLISH, GERMAN, FRENCH, SPANISH, ITALIAN, CHINESE
        };
        const short ChineseFallback[7] __attribute__((aligned(4))) = {
            CHINESE, ENGLISH, GERMAN, FRENCH, SPANISH, ITALIAN, JAPANESE
        };
    #elif defined(USG)
        const short JapaneseFallback[7] __attribute__((aligned(4))) = {
            JAPANESE, ENGLISH, GERMAN, FRENCH, SPANISH, ITALIAN, CHINESE
        };
        const short ChineseFallback[7] __attribute__((aligned(4))) = {
            CHINESE, ENGLISH, GERMAN, FRENCH, SPANISH, ITALIAN, JAPANESE
        };
        const short OtherFallback[7] __attribute__((aligned(4))) = {
            ENGLISH, GERMAN, FRENCH, SPANISH, ITALIAN, JAPANESE, CHINESE
        };
    #endif
    const short EnglishFallback[7] __attribute__((aligned(4))) = {
        ENGLISH, FRENCH, SPANISH, GERMAN, ITALIAN, JAPANESE, CHINESE
    };

#elif FW_REGION == KOR
    const short OtherFallback[8] = { ENGLISH, GERMAN, FRENCH, SPANISH, JAPANESE, KOREAN, ITALIAN, CHINESE };
    const int FocusCells[4] = { 9, 10, 11, 12 };
    const short KoreanFallback[8] = { KOREAN, ENGLISH, JAPANESE, GERMAN, FRENCH, SPANISH, ITALIAN, CHINESE };
    const short EnglishFallback[8] = { ENGLISH, FRENCH, SPANISH, GERMAN, JAPANESE, KOREAN, ITALIAN, CHINESE };
    const short JapaneseFallback[8] = { JAPANESE, ENGLISH, GERMAN, FRENCH, SPANISH, KOREAN, ITALIAN, CHINESE };
#endif

#if FW_REGION == INTL || FW_REGION == IQUE
    const int FocusCells[4] = { 9, 10, 11, 12 };
#endif

const short BootCells[20] = {
    5, 1, 2, 3, 4, 0, 6, 7, 8, 9, 10, 11,
    12, 12, 12, 12, 12, 12, 12, 12
};

const struct MenuButton MenuButtons[5] = {
    { 0,  84, 6, -1, 5 },
    { 0,  48, 2, 50, 3 },
    { 0,   0, 0, 52, 2 },
    { 0,   0, 1, 44, 0 },
    { 0, -48, 3, 46, 1 },
};

/* Q12 corners, clockwise from the upper left. / 从左上角起顺时针排列，坐标为 Q12。 */
#define POINT(x, y) { (x) * 4096, (y) * 4096 }
#define RECT(left, top, right, bottom) \
    { POINT(left, top), POINT(right, top), POINT(right, bottom), POINT(left, bottom) }

const struct FocusPoint FocusPositions[7][4] = {
    RECT(119, 174, 136, 186),
    RECT( 38, 126, 217, 161),
    RECT(134,  78, 217, 113),
    RECT( 38,  78, 121, 113),
    RECT( 38,  30, 217,  65),
    RECT(232, 174, 249, 186),
    RECT(  7, 174,  24, 186),
};
