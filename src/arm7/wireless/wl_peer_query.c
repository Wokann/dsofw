#include "wl_device.h"

/* MWCC emits these functions in reverse order. / MWCC 按定义逆序输出这组函数。 */
unsigned GetWlPeerState(unsigned index)
{
    return GetWlPeer(index)->state;
}

unsigned CanTransmitToWlPeer(unsigned index)
{
    return (WL_DEVICE->txAllowedPeers >> index) & 1;
}

unsigned IsWlPeerPowerSaving(unsigned index)
{
    return (WL_DEVICE->powerSavePeers >> index) & 1;
}

u16 *GetWlPeerAddress(unsigned index)
{
    return GetWlPeer(index)->address;
}

u16 GetWlPeerChallenge(unsigned index)
{
    return GetWlPeer(index)->challengeSeed;
}

unsigned GetWlPeerSequence(unsigned index)
{
    return GetWlPeer(index)->lastSequence;
}

unsigned GetWlPeerRate(unsigned index)
{
    return (GetWlPeer(index)->supportedRates & 2) ? 20 : 10;
}

unsigned GetWlPeerAssociationId(unsigned index)
{
    return GetWlPeer(index)->associationId;
}

unsigned GetWlPeerQueueLength(unsigned index)
{
    return GetWlPeer(index)->queued;
}
