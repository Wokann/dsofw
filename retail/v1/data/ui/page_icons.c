#include "color.h"
#include "page_icons.h"

#if FW_REGION == INTL
    #if FW_INTL_VERSION == 3
        unsigned short ChatBackdrop = RGB(0, 15, 0);
    #elif FW_INTL_VERSION == 4
        unsigned short ChatBackdrop = RGB(31, 31, 0);
    #elif FW_INTL_VERSION >= 5
        unsigned short ChatBackdrop = RGB(27, 0, 29);
    #endif
#elif FW_REGION == IQUE && defined(NTR)
    unsigned short ChatBackdrop = RGB(0, 15, 0);
#elif (FW_REGION == IQUE && defined(USG)) || FW_REGION == KOR
    unsigned short ChatBackdrop = RGB(27, 0, 29);
#endif

struct IconSet PageIcons = { { 16, 17, 18, 19 } };
struct IconSet AlternatePageIcons = { { 12, 13, 14, 15 } };
