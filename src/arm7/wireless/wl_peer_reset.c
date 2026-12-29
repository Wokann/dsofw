#include "wl_device.h"

void ResetWlPeer(u16 value, void *dst, u32 size);

void ResetWlPeers(void)
{
    struct WlPeer *peers = WL_DEVICE->settings.peers;

#if FW_REGION == INTL && FW_INTL_VERSION < 3
    unsigned i;
    /* Slot zero retains the broadcast address.
     * 保留 0 号槽中的广播地址。 */
    for (i = 1; i < WL_DEVICE->settings.peerLimit; i++) {
        volatile u16 zero = 0;
        ResetWlPeer(zero, &peers[i], sizeof(*peers) - sizeof(u16));
    }
    WL_DEVICE->peerCount = 1;
    WL_DEVICE->powerSavePeers = 0;
    WL_DEVICE->txAllowedPeers = 1;
    WL_DEVICE->inactivePeers = 0xfffe;
    WL_DEVICE->associationCount = 0;
    WL_DEVICE->associationMask = 1;
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    struct WlPeerState *state = &WL_DEVICE->peerState;
    unsigned limit = WL_DEVICE->settings.peerLimit;
    unsigned i;
    /* Slot zero retains the broadcast address.
     * 保留 0 号槽中的广播地址。 */
    for (i = 1; i < limit; i++) {
        volatile u16 zero = 0;
        ResetWlPeer(zero, &peers[i], sizeof(*peers) - sizeof(u16));
    }
    state->peerCount = 1;
    state->powerSavePeers = 0;
    state->txAllowedPeers = 1;
    state->inactivePeers = 0xfffe;
    state->associationCount = 0;
    state->associationMask = 1;
#endif
}
