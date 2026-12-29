#include "wl_device.h"

void ChangeWlPeerState(unsigned peer, unsigned state);
void ClearWlPeerTable(u16 value, void *dst, u32 size);
void ClearWlPeerMasks(u16 value, void *dst, u32 size);
void InitWlPeer(unsigned peer, const u16 *address);

#if FW_REGION == INTL && FW_INTL_VERSION < 3
    static const u16 BroadcastAddress[3] = { 0xffff, 0xffff, 0xffff };
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    extern const u16 WlBroadcastAddress[3];
#endif

void InitWlPeerTable(void)
{
    struct WlPeer *peers = WL_DEVICE->settings.peers;
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    #define PEER_LIMIT WL_DEVICE->settings.peerLimit
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    unsigned limit = WL_DEVICE->settings.peerLimit;
#define PEER_LIMIT limit
#endif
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
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    InitWlPeer(0, BroadcastAddress);
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    InitWlPeer(0, WlBroadcastAddress);
#endif
    ChangeWlPeerState(0, WL_ACTIVE);
}
