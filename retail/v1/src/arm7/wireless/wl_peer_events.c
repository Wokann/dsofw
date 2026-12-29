#include "wl_device.h"

void ChangeWlPeerState(unsigned peer, unsigned state);
void CopyWlAddress(u16 *dst, const u16 *src);
void ClearWlPeer(u16 value, void *dst, u32 size);
void InitWlPeer(unsigned peer, const u16 *address);

void InitWlPeer(unsigned index, const u16 *address)
{
    struct WlPeer *peer = &WL_DEVICE->settings.peers[index];
    volatile u16 zero;
    if (!peer->state)
        WL_DEVICE->peerCount++;
    zero = 0;
    /* Leave the final halfword intact as the lifetime limit.
     * 最后一个半字是节点存活上限，清零时保留。 */
    ClearWlPeer(zero, peer, sizeof(*peer) - sizeof(u16));
    SetWlPeerPowerSave((u16)index, 0);

#if FW_REGION == INTL && FW_INTL_VERSION < 3
    WL_DEVICE->txAllowedPeers |= 1u << index;
    CopyWlAddress(peer->address, address);
    peer->lastSequence = 0xffff;
    peer->supportedRates = WL_DEVICE->link.rates.supported;
    peer->txRate = WL_DEVICE->link.defaultTxRate;
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    ResumeWlPeerTx(index);
    CopyWlAddress(peer->address, address);
    peer->lastSequence = 0xffff;
    peer->supportedRates = WL_DEVICE->link.rates.supported;
#endif

    peer->lifetime = peer->lifetimeLimit;
    ChangeWlPeerState((u16)(unsigned)index, WL_READY);
}
