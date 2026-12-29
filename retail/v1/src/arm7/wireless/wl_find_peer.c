#include "wl_device.h"

void InitWlPeer(unsigned peer, const u16 *address);

unsigned FindWlPeer(const u16 *address)
{
    u16 first;
    struct WlPeer *peer;
    unsigned i;
    u16 count;
    unsigned seen;
    unsigned limit;

    first = address[0];
    i = 1;
    if (first & 1)
        return 0;
    count = WL_DEVICE->peerCount;
    if (count > 1) {
        peer = WL_DEVICE->settings.peers + 1;
        seen = 0;
        limit = WL_DEVICE->settings.peerLimit;
        for (; i < limit; i++, peer++) {
            if (peer->state) {
                if (peer->address[2] == address[2] && peer->address[1] == address[1]
                    && peer->address[0] == first)
                    return i;
                if (++seen >= count)
                    break;
            }
        }
    }

    return 0xff;
}

unsigned GetOrCreateWlPeer(const u16 *address)
{
    struct WlPeer *peer;
    unsigned i;
    unsigned freeSlot;
    u16 count;
    unsigned seen;
    unsigned limit;
    u16 first;
    unsigned shortest, capacity;

    first = address[0];
    i = 1;
    if (first & 1)
        return 0;
    count = WL_DEVICE->peerCount;
    if (count > 1) {
        peer = WL_DEVICE->settings.peers + 1;
        freeSlot = 0;
        seen = 0;
        limit = WL_DEVICE->settings.peerLimit;
        for (; i < limit; i++, peer++) {
            if (peer->state) {
                if (peer->address[2] == address[2] && peer->address[1] == address[1]
                    && peer->address[0] == first)
                    return i;
                if (++seen >= count)
                    break;
            } else if (!freeSlot) {
                freeSlot = i;
            }
        }
        if (freeSlot)
            i = freeSlot;
    }
    /* Full table: skip busy peers and frames still queued.
     * 表满时仅替换状态低于 0x30 且无待发帧的对端。 */
    capacity = WL_DEVICE->settings.peerLimit;
    if (i >= capacity) {
        struct WlPeer *peers = WL_DEVICE->settings.peers;
        unsigned j;

        shortest = 0x10000;
        j = 1;
        i = 0;
        for (; j < capacity; j++) {
            if (peers[j].state < 0x30 && !peers[j].queued && shortest > peers[j].lifetime) {
                shortest = peers[j].lifetime;
                i = j;
            }
        }
        if (!i)
            return 0xff;
    }

    InitWlPeer(i, address);
    return i;
}
