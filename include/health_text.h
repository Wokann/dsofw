#ifndef HEALTH_TEXT_H
#define HEALTH_TEXT_H

#include "text_data.h"
#include "health_messages.h"

struct HealthText {
    struct {
        char magic[4];
        u16 id, count;
        struct TextEntry entries[5];
        u16 text0[LENGTH(HEALTH_FRENCH_0)];
        u16 text1[LENGTH(HEALTH_FRENCH_1)];
        u16 text2[LENGTH(HEALTH_FRENCH_2)];
        u16 text3[LENGTH(HEALTH_FRENCH_3)];
        u16 text4[LENGTH(HEALTH_FRENCH_4)];
    } french;
    struct {
        char magic[4];
        u16 id, count;
        struct TextEntry entries[5];
        u16 text0[LENGTH(HEALTH_GERMAN_0)];
        u16 text1[LENGTH(HEALTH_GERMAN_1)];
        u16 text2[LENGTH(HEALTH_GERMAN_2)];
        u16 text3[LENGTH(HEALTH_GERMAN_3)];
        u16 text4[LENGTH(HEALTH_GERMAN_4)];
    } german;
#if FW_REGION == INTL || FW_REGION == IQUE || defined(EXTEND_8_LANGUAGES)
    struct {
        char magic[4];
        u16 id, count;
        struct TextEntry entries[5];
        u16 text0[LENGTH(HEALTH_ITALIAN_0)];
        u16 text1[LENGTH(HEALTH_ITALIAN_1)];
        u16 text2[LENGTH(HEALTH_ITALIAN_2)];
        u16 text3[LENGTH(HEALTH_ITALIAN_3)];
        u16 text4[LENGTH(HEALTH_ITALIAN_4)];
    } italian;
#endif
#if FW_REGION == KOR
    struct {
        char magic[4];
        u16 id, count;
        struct TextEntry entries[5];
        u16 text0[LENGTH(HEALTH_KOREAN_0)];
        u16 text1[LENGTH(HEALTH_KOREAN_1)];
        u16 text2[LENGTH(HEALTH_KOREAN_2)];
        u16 text3[LENGTH(HEALTH_KOREAN_3)];
        u16 text4[LENGTH(HEALTH_KOREAN_4)];
    } korean;
#endif

    struct {
        char magic[4];
        u16 id, count;

    #if FW_REGION == INTL || FW_REGION == KOR
        struct TextEntry entries[22];
        u16 text0[LENGTH(HEALTH_JAPANESE_0)];
        u16 text1[LENGTH(HEALTH_JAPANESE_1)];
        u16 text2[LENGTH(HEALTH_JAPANESE_2)];
        u16 text3[LENGTH(HEALTH_JAPANESE_3)];
        u16 text4[LENGTH(HEALTH_JAPANESE_4)];
        u16 text5[LENGTH(HEALTH_JAPANESE_5)];
        u16 text6[LENGTH(HEALTH_JAPANESE_6)];
        u16 text7[LENGTH(HEALTH_JAPANESE_7)];
        u16 text8[LENGTH(HEALTH_JAPANESE_8)];
        u16 text9[LENGTH(HEALTH_JAPANESE_9)];
        u16 text10[LENGTH(HEALTH_JAPANESE_10)];
        u16 text11[LENGTH(HEALTH_JAPANESE_11)];
        u16 text12[LENGTH(HEALTH_JAPANESE_12)];
        u16 text13[LENGTH(HEALTH_JAPANESE_13)];
        u16 text14[LENGTH(HEALTH_JAPANESE_14)];
        u16 text15[LENGTH(HEALTH_JAPANESE_15)];
        u16 text16[LENGTH(HEALTH_JAPANESE_16)];
        u16 text17[LENGTH(HEALTH_JAPANESE_17)];
        u16 text18[LENGTH(HEALTH_JAPANESE_18)];
        u16 text19[LENGTH(HEALTH_JAPANESE_19)];
        u16 text20[LENGTH(HEALTH_JAPANESE_20)];
        u16 text21[LENGTH(HEALTH_JAPANESE_21)];
    #elif FW_REGION == IQUE
        struct TextEntry entries[2];
        u16 text0[LENGTH(HEALTH_CHINESE_0)];
        u16 text1[LENGTH(HEALTH_CHINESE_1)];
    #endif
    } primary;
#ifdef EXTEND_8_LANGUAGES
    struct {
        char magic[4];
        u16 id, count;
        struct TextEntry entries[2];
        u16 text0[LENGTH(HEALTH_CHINESE_0)];
        u16 text1[LENGTH(HEALTH_CHINESE_1)];
    } chinese;
#endif
    struct {
        char magic[4];
        u16 id, count;
        struct TextEntry entries[5];
        u16 text0[LENGTH(HEALTH_SPANISH_0)];
        u16 text1[LENGTH(HEALTH_SPANISH_1)];
        u16 text2[LENGTH(HEALTH_SPANISH_2)];
        u16 text3[LENGTH(HEALTH_SPANISH_3)];
        u16 text4[LENGTH(HEALTH_SPANISH_4)];
    } spanish;
    struct {
        char magic[4];
        u16 id, count;
        struct TextEntry entries[6];
        u16 text0[LENGTH(HEALTH_ENGLISH_0)];
        u16 text1[LENGTH(HEALTH_ENGLISH_1)];
        u16 text2[LENGTH(HEALTH_ENGLISH_2)];
        u16 text3[LENGTH(HEALTH_ENGLISH_3)];
        u16 text4[LENGTH(HEALTH_ENGLISH_4)];
        u16 text5[LENGTH(HEALTH_ENGLISH_5)];
    } english;
};

extern const struct HealthText HealthText;

#endif
