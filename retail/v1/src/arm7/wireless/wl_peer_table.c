#include "wl_device.h"

void ChangeWlPeerState(unsigned peer, unsigned state);
void ClearWlPeerTable(u16 value, void *dst, u32 size);
void ClearWlPeerMasks(u16 value, void *dst, u32 size);
void InitWlPeer(unsigned peer, const u16 *address);

static const u16 BroadcastAddress[3] = { 0xffff, 0xffff, 0xffff };

void InitWlPeerTable(void)
{
    struct WlPeer *peers = WL_DEVICE->settings.peers;
    #define PEER_LIMIT WL_DEVICE->settings.peerLimit
    unsigned i;
    volatile u16 zero = 0;
    ClearWlPeerTable(zero, peers, sizeof(*peers) * PEER_LIMIT);
    {
        volatile u16 zero = 0;
        ClearWlPeerMasks(zero, &WL_DEVICE->peerCount, 12);
    }
    peers[0].lifetimeLimit = 0xffff;
    for (i = 1; i < PEER_LIMIT; i++)
        peers[i].lifetimeLimit = 0xffff;
#undef PEER_LIMIT
    InitWlPeer(0, BroadcastAddress);
    ChangeWlPeerState(0, WL_ACTIVE);
}
