#include "wl_service_calls.h"
#include "wl_device.h"

void EnableWlTxPower(void);
void RequestWlTxPowerDown(void);

unsigned AllocateWlAssociation(unsigned index)
{
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    u32 mask = DisableWlIrqs(WL_QUEUE_IRQ);
    unsigned id, bit;

    for (id = 1, bit = 2; id < 16; id++, bit <<= 1) {
        if (!(WL_DEVICE->associationMask & bit)) {
            WL_DEVICE->associationMask |= bit;
            WL_DEVICE->associationCount++;
            if (WL_DEVICE->associationCount == 1)
                EnableWlTxPower();
            WL_DEVICE->settings.peers[index].associationId = id;
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    struct WlPeerState *state = &WL_DEVICE->peerState;
    u32 mask = DisableWlIrqs(WL_QUEUE_IRQ);
    unsigned id;
    register unsigned bit;

    for (id = 1, bit = 2; id < 16; id++, bit <<= 1) {
        if (!(state->associationMask & bit)) {
            state->associationMask |= bit;
            state->associationCount++;
            if (state->associationCount == 1)
                EnableWlTxPower();
            GetWlPeer(index)->associationId = id;
#endif

            EnableWlIrqs(mask);
            return id;
        }
    }
    EnableWlIrqs(mask);
    return 0;
}

#if FW_REGION == INTL && FW_INTL_VERSION < 3
void ReleaseWlAssociation(unsigned index)
{
    unsigned bit = 1 << WL_DEVICE->settings.peers[index].associationId;

    WL_DEVICE->settings.peers[index].associationId = 0;
    WL_DEVICE->associationMask &= ~bit;
    WL_DEVICE->associationCount--;
    if (!WL_DEVICE->associationCount)
        RequestWlTxPowerDown();
}
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
void SetWlTxPowerDown(void);

void ReleaseWlAssociation(unsigned index)
{
    struct WlDevice *dev = WL_DEVICE;
    unsigned id;

    ClearWlTrafficBit(index);
    id = GetWlPeerAssociationId(index);
    GetWlPeer(index)->associationId = 0;
    dev->associationMask = dev->associationMask & ~(1 << id);
    dev->associationCount = dev->associationCount - 1;
    if (!dev->associationCount)
        SetWlTxPowerDown();
}
#endif
