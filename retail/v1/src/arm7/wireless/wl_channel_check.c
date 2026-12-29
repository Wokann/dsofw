#include "wl_device.h"
#include "wl_registers.h"

void UpdateWlRateTiming(void);

#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR

unsigned WlChannelEnabled(unsigned channel)
{
    return (1u << channel) & WL_DEVICE->settings.enabledChannels;
}

#endif

void UpdateWlRateTiming(void);
