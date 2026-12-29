#include "wl_device.h"

void ResetWlPeer(u16 value, void *dst, u32 size);

void ResetWlPeers(void)
{
    struct WlPeer *peers = WL_DEVICE->settings.peers;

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
}
