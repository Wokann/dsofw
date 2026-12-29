#include "boot_channel.h"

void (*PxiChannel1UserCallbackSlot)(void);

void InitPxiChannel1Callback(void (*callback)(void))
{
    Arm7InitPxi();
    PxiChannel1UserCallbackSlot = callback;
    if (BOOT_PARAMETERS->mode != BOOT_PARAMETER_DOWNLOAD)
        BOOT_PARAMETERS->mode = BOOT_PARAMETER_LOCAL;
    Arm7SetPxiReceiveCallback(1, PxiChannel1Callback);
}
