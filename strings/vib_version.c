#include "text_data.h"

#if FW_REGION == INTL && FW_INTL_VERSION == 1
    const char VibBuildIdentifier[20] = UTF8("VIB2.11Oct  5 2004");
#elif FW_REGION == INTL && FW_INTL_VERSION == 2
    const char VibBuildIdentifier[20] = UTF8("VIB2.11Nov 26 2004");
#elif FW_REGION == INTL && FW_INTL_VERSION == 3
    const char VibBuildIdentifier[20] = UTF8("VIB2.11Feb 28 2005");
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 4) || FW_REGION == IQUE || FW_REGION == KOR
    const char VibBuildIdentifier[20] = UTF8("VIB2.11May 26 2005");
#endif
