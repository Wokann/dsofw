#include "text_data.h"

#if FW_REGION == INTL && FW_INTL_VERSION < 3
    const char EmbeddedVersionText[] = UTF8("2.10.00");
#elif defined(NTR)
    const char EmbeddedVersionText[] = UTF8("2.37.00");
#elif defined(USG)
    const char EmbeddedVersionText[] = UTF8("2.37.01");
#endif
