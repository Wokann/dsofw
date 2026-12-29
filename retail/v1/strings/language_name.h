#ifndef LANGUAGE_NAME_H
#define LANGUAGE_NAME_H

#define LANGUAGE_NAME_JAPANESE "日本語"
#define LANGUAGE_NAME_ENGLISH  "English"
#define LANGUAGE_NAME_FRENCH   "Français"
#define LANGUAGE_NAME_GERMAN   "Deutsch"
#define LANGUAGE_NAME_ITALIAN  "Italiano"
#define LANGUAGE_NAME_SPANISH  "Español"
#define LANGUAGE_NAME_CHINESE  "中文"
#define LANGUAGE_NAME_KOREAN   "한국어"

/* Language pairs that share a slot. / 共用同一位置的语言。 */
#if FW_REGION == INTL || FW_REGION == KOR
    #define JAPANESE_OR_CHINESE(ja, zh) ja
#elif FW_REGION == IQUE
    #define JAPANESE_OR_CHINESE(ja, zh) zh
#endif

#if FW_REGION == INTL || FW_REGION == IQUE
    #define ITALIAN_OR_KOREAN(it, ko) it
#elif FW_REGION == KOR
    #define ITALIAN_OR_KOREAN(it, ko) ko
#endif

#endif
