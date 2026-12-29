#ifndef FIRMWARE_CONFIG_H
#define FIRMWARE_CONFIG_H

/* Each region has its own version macro. / 各区域仅定义自己的版本宏。 */
#define INTL 1
#define IQUE 2
#define KOR  3

#if FW_REGION == INTL
    #if defined(FW_IQUE_VERSION) || defined(FW_KOR_VERSION)
        #error Version macro does not match the firmware region
    #endif
    #if FW_INTL_VERSION >= 1 && FW_INTL_VERSION <= 5
        #define NTR 1
    #elif FW_INTL_VERSION == 6 || FW_INTL_VERSION == 7
        #define USG 1
    #else
        #error Unsupported international firmware version
    #endif
#elif FW_REGION == IQUE
    #if defined(FW_INTL_VERSION) || defined(FW_KOR_VERSION)
        #error Version macro does not match the firmware region
    #endif
    #if FW_IQUE_VERSION == 1
        #define NTR 1
    #elif FW_IQUE_VERSION == 2
        #define USG 1
    #else
        #error Unsupported iQue firmware version
    #endif
#elif FW_REGION == KOR
    #if defined(FW_INTL_VERSION) || defined(FW_IQUE_VERSION)
        #error Version macro does not match the firmware region
    #endif
    #if FW_KOR_VERSION == 1
        #define USG 1
    #else
        #error Unsupported Korean firmware version
    #endif
#else
    #error Unsupported firmware region
#endif

#endif
