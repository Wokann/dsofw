#include "wl_device.h"
#include "wl_registers.h"

void UpdateWlRateTiming(void);

#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR

int WlAddressesEqual(const u16 *a, const u16 *b)
{
    if (a[2] == b[2] && a[1] == b[1] && a[0] == b[0])
        return 1;
    return 0;
}
#endif

void UpdateWlRateTiming(void);
