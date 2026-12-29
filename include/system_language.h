#ifndef SYSTEM_LANGUAGE_H
#define SYSTEM_LANGUAGE_H

#include "user_settings.h"

#if FW_REGION == INTL
    #define SYSTEM_LANGUAGE USER_SETTINGS->language
#elif FW_REGION == IQUE || FW_REGION == KOR
    #if FW_REGION == IQUE
        enum { REGION_LANGUAGE = CHINESE, SUPPORTED_LANGUAGES = 0x7e };
    #elif FW_REGION == KOR
        enum { REGION_LANGUAGE = KOREAN, SUPPORTED_LANGUAGES = 0xaf };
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
