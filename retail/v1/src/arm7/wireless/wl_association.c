#include "wl_service_calls.h"
#include "wl_device.h"

void EnableWlTxPower(void);
void RequestWlTxPowerDown(void);

unsigned AllocateWlAssociation(unsigned index)
{
    u32 mask = DisableWlIrqs(WL_QUEUE_IRQ);
    unsigned id, bit;

    for (id = 1, bit = 2; id < 16; id++, bit <<= 1) {
        if (!(WL_DEVICE->associationMask & bit)) {
            WL_DEVICE->associationMask |= bit;
            WL_DEVICE->associationCount++;
            if (WL_DEVICE->associationCount == 1)
                EnableWlTxPower();
            WL_DEVICE->settings.peers[index].associationId = id;

            EnableWlIrqs(mask);
            return id;
        }
    }
    EnableWlIrqs(mask);
    return 0;
}

void ReleaseWlAssociation(unsigned index)
{
    unsigned bit = 1 << WL_DEVICE->settings.peers[index].associationId;

    WL_DEVICE->settings.peers[index].associationId = 0;
    WL_DEVICE->associationMask &= ~bit;
    WL_DEVICE->associationCount--;
    if (!WL_DEVICE->associationCount)
        RequestWlTxPowerDown();
}
