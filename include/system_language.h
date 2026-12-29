#ifndef SYSTEM_LANGUAGE_H
#define SYSTEM_LANGUAGE_H

#include "user_settings.h"

#if FW_REGION == INTL
    #define SYSTEM_LANGUAGE USER_SETTINGS->language
#elif FW_REGION == IQUE || FW_REGION == KOR
    /* Flash stores one bit per language ID. / 每个语言编号对应一个支持位。 */
    #define LANGUAGE_BIT(id) (1u << (id))
    #define INTL_LANGUAGES (LANGUAGE_BIT(JAPANESE) | LANGUAGE_BIT(ENGLISH) | \
                            LANGUAGE_BIT(FRENCH)   | LANGUAGE_BIT(GERMAN)  | \
                            LANGUAGE_BIT(ITALIAN)  | LANGUAGE_BIT(SPANISH))
    #define IQUE_LANGUAGES ((INTL_LANGUAGES & ~LANGUAGE_BIT(JAPANESE)) | LANGUAGE_BIT(CHINESE))
    #define KOR_LANGUAGES  ((INTL_LANGUAGES & ~LANGUAGE_BIT(ITALIAN))  | LANGUAGE_BIT(KOREAN))

    #if FW_REGION == IQUE
        enum { REGION_LANGUAGE = CHINESE };
        #define SUPPORTED_LANGUAGES IQUE_LANGUAGES
    #elif FW_REGION == KOR
        enum { REGION_LANGUAGE = KOREAN };
        #ifdef EXTEND_8_LANGUAGES
            #define SUPPORTED_LANGUAGES (INTL_LANGUAGES | LANGUAGE_BIT(CHINESE) | LANGUAGE_BIT(KOREAN))
        #else
            #define SUPPORTED_LANGUAGES KOR_LANGUAGES
        #endif
    #endif

    struct LanguageSettings {
        unsigned char version, language;
        u16 supported;
        unsigned char reserved[134];
    };

    extern struct LanguageSettings ExtendedLanguage;
    #define SYSTEM_LANGUAGE ExtendedLanguage.language
#endif

#endif
