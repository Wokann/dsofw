#include "health_text.h"

#define COUNT(name) (sizeof(HealthText.name.entries) / sizeof(struct TextEntry))
#define STRING(name, field) (OFFSET(HealthText, name.field) - OFFSET(HealthText, name))

const struct HealthText HealthText = {
    .french = { "JNLL", 15, COUNT(french), {
        { AXIS(128, 1, 1), AXIS(101, 0, 0), 1, 6, STYLE(1, 0, 5), STRING(french, text0) },
        { AXIS(129, 1, 1), AXIS(42, 0, 0), 1, 6, STYLE(0, 0, 5), STRING(french, text1) },
        { AXIS(128, 1, 1), AXIS(166, 0, 0), 1, 0, STYLE(0, 0, 8), STRING(french, text2) },
        { AXIS(133, 1, 1), AXIS(14, 0, 0), 1, 0, STYLE(3, 0, 5), STRING(french, text3) },
        { AXIS(128, 1, 0), AXIS(141, 0, 0), 1, 0, STYLE(0, 0, 1), STRING(french, text4) },
    },
        .text0 = HEALTH_FRENCH_0,
        .text1 = HEALTH_FRENCH_1,
        .text2 = HEALTH_FRENCH_2,
        .text3 = HEALTH_FRENCH_3,
        .text4 = HEALTH_FRENCH_4
    },
    .german = { "JNLL", 15, COUNT(german), {
        { AXIS(128, 1, 1), AXIS(119, 0, 0), 1, 6, STYLE(1, 0, 5), STRING(german, text0) },
        { AXIS(128, 1, 1), AXIS(42, 0, 0), 1, 6, STYLE(0, 0, 5), STRING(german, text1) },
        { AXIS(128, 1, 1), AXIS(166, 0, 0), 1, 4, STYLE(0, 0, 8), STRING(german, text2) },
        { AXIS(137, 1, 1), AXIS(14, 0, 0), 1, 0, STYLE(3, 0, 5), STRING(german, text3) },
        { AXIS(128, 1, 0), AXIS(145, 0, 0), 1, 0, STYLE(0, 0, 1), STRING(german, text4) },
    },
        .text0 = HEALTH_GERMAN_0,
        .text1 = HEALTH_GERMAN_1,
        .text2 = HEALTH_GERMAN_2,
        .text3 = HEALTH_GERMAN_3,
        .text4 = HEALTH_GERMAN_4
    },
#if FW_REGION == INTL || FW_REGION == IQUE || defined(EXTEND_8_LANGUAGES)
    .italian = { "JNLL", 15, COUNT(italian), {
        { AXIS(128, 1, 1), AXIS(119, 0, 0), 1, 6, STYLE(1, 0, 5), STRING(italian, text0) },
        { AXIS(129, 1, 1), AXIS(42, 0, 0), 1, 6, STYLE(0, 0, 5), STRING(italian, text1) },
        { AXIS(128, 1, 1), AXIS(166, 0, 0), 1, 0, STYLE(0, 0, 8), STRING(italian, text2) },
        { AXIS(45, 0, 1), AXIS(14, 0, 0), 1, 0, STYLE(3, 0, 5), STRING(italian, text3) },
        { AXIS(128, 1, 0), AXIS(145, 0, 0), 1, 0, STYLE(0, 0, 1), STRING(italian, text4) },
    },
        .text0 = HEALTH_ITALIAN_0,
        .text1 = HEALTH_ITALIAN_1,
        .text2 = HEALTH_ITALIAN_2,
        .text3 = HEALTH_ITALIAN_3,
        .text4 = HEALTH_ITALIAN_4
    },
#endif
#if FW_REGION == KOR
    .korean = { "JNLL", 15, COUNT(korean), {
        { AXIS(129, 1, 0), AXIS(42, 0, 0), 1, 6, STYLE(0, 0, 5), STRING(korean, text0) },
        { AXIS(129, 1, 1), AXIS(166, 0, 0), 1, 0, STYLE(0, 0, 8), STRING(korean, text1) },
        { AXIS(137, 1, 1), AXIS(12, 0, 0), 1, 0, STYLE(3, 0, 5), STRING(korean, text2) },
        { AXIS(129, 1, 0), AXIS(142, 0, 0), 1, 0, STYLE(0, 0, 1), STRING(korean, text3) },
        { AXIS(129, 1, 1), AXIS(126, 0, 0), 1, 0, STYLE(0, 0, 5), STRING(korean, text4) },
    },
        .text0 = HEALTH_KOREAN_0,
        .text1 = HEALTH_KOREAN_1,
        .text2 = HEALTH_KOREAN_2,
        .text3 = HEALTH_KOREAN_3,
        .text4 = HEALTH_KOREAN_4
    },
#endif

#if FW_REGION == INTL || FW_REGION == KOR
    #if FW_REGION == INTL
    .primary = { "JNLL", 30347, COUNT(primary), {
    #elif FW_REGION == KOR
    .primary = { "JNLL", 32669, COUNT(primary), {
    #endif
        { AXIS(67, 0, 1), AXIS(16, 0, 0), 1, 0, STYLE(3, 0, 5), STRING(primary, text0) },
        { AXIS(130, 1, 0), AXIS(49, 0, 0), 1, 10, STYLE(0, 0, 5), STRING(primary, text1) },
        { AXIS(15, 0, 0), AXIS(123, 0, 0), 1, 0, STYLE(0, 0, 5), STRING(primary, text2) },
        { AXIS(60, 0, 0), AXIS(141, 0, 0), 1, 0, STYLE(0, 0, 1), STRING(primary, text3) },
        { AXIS(40, 0, 0), AXIS(167, 0, 0), 1, 0, STYLE(0, 0, 8), STRING(primary, text4) },
        { AXIS(56, 0, 0), AXIS(41, 0, 0), 1, 14, STYLE(2, 0, 2), STRING(primary, text5) },
        { AXIS(90, 0, 0), AXIS(159, 0, 0), 1, 0, STYLE(2, 0, 7), STRING(primary, text6) },
        { AXIS(132, 0, 0), AXIS(41, 0, 0), 1, 0, STYLE(2, 0, 2), STRING(primary, text7) },
        { AXIS(68, 0, 1), AXIS(8, 0, 0), 1, 0, STYLE(2, 0, 2), STRING(primary, text8) },
        { AXIS(11, 0, 1), AXIS(85, 0, 0), 1, 0, STYLE(2, 0, 2), STRING(primary, text9) },
        { AXIS(14, 0, 1), AXIS(41, 0, 0), 1, 14, STYLE(2, 0, 2), STRING(primary, text10) },
        { AXIS(167, 0, 0), AXIS(41, 0, 0), 1, 14, STYLE(2, 0, 2), STRING(primary, text11) },
        { AXIS(42, 0, 0), AXIS(85, 0, 0), 1, 0, STYLE(2, 0, 2), STRING(primary, text12) },
        { AXIS(84, 0, 0), AXIS(63, 0, 0), 1, 14, STYLE(2, 0, 2), STRING(primary, text13) },
        { AXIS(97, 0, 1), AXIS(8, 0, 0), 1, 0, STYLE(2, 0, 2), STRING(primary, text14) },
        { AXIS(134, 0, 0), AXIS(8, 0, 0), 1, 0, STYLE(2, 0, 2), STRING(primary, text15) },
        { AXIS(146, 0, 0), AXIS(115, 0, 0), 1, 0, STYLE(2, 0, 2), STRING(primary, text16) },
        { AXIS(133, 0, 0), AXIS(85, 0, 0), 1, 0, STYLE(2, 0, 2), STRING(primary, text17) },
        { AXIS(104, 0, 0), AXIS(85, 0, 0), 1, 0, STYLE(2, 0, 2), STRING(primary, text18) },
        { AXIS(33, 0, 0), AXIS(115, 0, 0), 1, 0, STYLE(2, 0, 2), STRING(primary, text19) },
        { AXIS(167, 0, 0), AXIS(85, 0, 0), 1, 0, STYLE(2, 0, 2), STRING(primary, text20) },
        { AXIS(40, 0, 0), AXIS(159, 0, 0), 1, 0, STYLE(2, 0, 7), STRING(primary, text21) },
    },
        .text0 = HEALTH_JAPANESE_0,
        .text1 = HEALTH_JAPANESE_1,
        .text2 = HEALTH_JAPANESE_2,
        .text3 = HEALTH_JAPANESE_3,
        .text4 = HEALTH_JAPANESE_4,
        .text5 = HEALTH_JAPANESE_5,
        .text6 = HEALTH_JAPANESE_6,
        .text7 = HEALTH_JAPANESE_7,
        .text8 = HEALTH_JAPANESE_8,
        .text9 = HEALTH_JAPANESE_9,
        .text10 = HEALTH_JAPANESE_10,
        .text11 = HEALTH_JAPANESE_11,
        .text12 = HEALTH_JAPANESE_12,
        .text13 = HEALTH_JAPANESE_13,
        .text14 = HEALTH_JAPANESE_14,
        .text15 = HEALTH_JAPANESE_15,
        .text16 = HEALTH_JAPANESE_16,
        .text17 = HEALTH_JAPANESE_17,
        .text18 = HEALTH_JAPANESE_18,
        .text19 = HEALTH_JAPANESE_19,
        .text20 = HEALTH_JAPANESE_20,
        .text21 = HEALTH_JAPANESE_21
    },
#endif
#if FW_REGION == IQUE || defined(EXTEND_8_LANGUAGES)
    #ifdef EXTEND_8_LANGUAGES
        #define CHINESE_LAYOUT chinese
    #else
        #define CHINESE_LAYOUT primary
    #endif
    .CHINESE_LAYOUT = { "JNLL", 32669, COUNT(CHINESE_LAYOUT), {
        { AXIS(130, 1, 1), AXIS(80, 0, 0), 1, 6, STYLE(0, 0, 5), STRING(CHINESE_LAYOUT, text0) },
        { AXIS(129, 1, 1), AXIS(166, 0, 0), 1, 0, STYLE(0, 0, 8), STRING(CHINESE_LAYOUT, text1) },
    },
        .text0 = HEALTH_CHINESE_0,
        .text1 = HEALTH_CHINESE_1,
    },
    #undef CHINESE_LAYOUT
#endif
    .spanish = { "JNLL", 15, COUNT(spanish), {
        { AXIS(128, 1, 1), AXIS(119, 0, 0), 1, 6, STYLE(1, 0, 5), STRING(spanish, text0) },
        { AXIS(129, 1, 1), AXIS(42, 0, 0), 1, 6, STYLE(0, 0, 5), STRING(spanish, text1) },
        { AXIS(128, 1, 1), AXIS(166, 0, 0), 1, 0, STYLE(0, 0, 8), STRING(spanish, text2) },
        { AXIS(136, 1, 1), AXIS(14, 0, 0), 1, 0, STYLE(3, 0, 5), STRING(spanish, text3) },
        { AXIS(128, 1, 0), AXIS(145, 0, 0), 1, 0, STYLE(0, 0, 1), STRING(spanish, text4) },
    },
        .text0 = HEALTH_SPANISH_0,
        .text1 = HEALTH_SPANISH_1,
        .text2 = HEALTH_SPANISH_2,
        .text3 = HEALTH_SPANISH_3,
        .text4 = HEALTH_SPANISH_4
    },
    .english = { "JNLL", 15, COUNT(english), {
        { AXIS(183, 1, 1), AXIS(14, 0, 0), 2, 0, STYLE(3, 0, 5), STRING(english, text0) },
        { AXIS(128, 1, 1), AXIS(126, 0, 0), 1, 6, STYLE(1, 0, 5), STRING(english, text1) },
        { AXIS(128, 1, 1), AXIS(42, 0, 0), 1, 6, STYLE(0, 0, 5), STRING(english, text2) },
        { AXIS(128, 1, 0), AXIS(141, 0, 0), 1, 0, STYLE(0, 0, 1), STRING(english, text3) },
        { AXIS(128, 1, 0), AXIS(166, 0, 0), 1, 0, STYLE(0, 0, 8), STRING(english, text4) },
        { AXIS(42, 0, 1), AXIS(14, 0, 0), 2, 0, STYLE(3, 0, 5), STRING(english, text5) },
    },
        .text0 = HEALTH_ENGLISH_0,
        .text1 = HEALTH_ENGLISH_1,
        .text2 = HEALTH_ENGLISH_2,
        .text3 = HEALTH_ENGLISH_3,
        .text4 = HEALTH_ENGLISH_4,
        .text5 = HEALTH_ENGLISH_5
    },
};
