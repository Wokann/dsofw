#include "wl_device.h"

/* MWCC emits these functions in reverse order. / MWCC 按定义逆序输出这组函数。 */
void SuspendWlPeerTx(unsigned index)
{
    if (GetWlPeerState(index) == WL_ACTIVE)
        WL_DEVICE->txAllowedPeers = WL_DEVICE->txAllowedPeers & ~(1 << index);
}

void ResumeWlPeerTx(unsigned index)
{
    WL_DEVICE->txAllowedPeers = WL_DEVICE->txAllowedPeers | (1 << index);
}

void SetWlPeerCapability(unsigned index, unsigned value)
{
    GetWlPeer(index)->capability = value;
}

void SetWlPeerRates(unsigned index, unsigned value)
{
    GetWlPeer(index)->supportedRates = value;
}

void SetWlPeerSequence(unsigned index, unsigned value)
{
    GetWlPeer(index)->lastSequence = value;
}

void SetWlPeerChallenge(unsigned index, unsigned value)
{
    GetWlPeer(index)->challengeSeed = value;
}

void RefreshWlPeerLifetime(unsigned index)
{
    WL_DEVICE->settings.peers[index].lifetime = WL_DEVICE->settings.peers[index].lifetimeLimit;
}
