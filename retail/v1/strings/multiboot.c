#include "text_data.h"

#if FW_REGION == INTL && FW_INTL_VERSION < 3
    #define IDENTIFIER_LENGTH 14
#elif FW_REGION == INTL && FW_INTL_VERSION >= 3
    #define IDENTIFIER_LENGTH 12
#endif

u16 MultiBootIdentifier[IDENTIFIER_LENGTH] = UTF16("multiboot");
