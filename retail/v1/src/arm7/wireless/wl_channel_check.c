#include "wl_device.h"
#include "wl_registers.h"

void UpdateWlRateTiming(void);

unsigned WlChannelEnabled(unsigned channel)
{
    return (1u << channel) & WL_DEVICE->settings.enabledChannels;
}

void UpdateWlRateTiming(void);
