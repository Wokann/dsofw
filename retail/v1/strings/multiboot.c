#include "text_data.h"

#if FW_REGION == INTL && FW_INTL_VERSION < 3
    #define IDENTIFIER_LENGTH 14
#elif FW_REGION == INTL && FW_INTL_VERSION >= 3
    #define IDENTIFIER_LENGTH 12
#elif FW_REGION == IQUE || FW_REGION == KOR
    #define IDENTIFIER_LENGTH 10
#endif

u16 MultiBootIdentifier[IDENTIFIER_LENGTH] = UTF16("multiboot");
