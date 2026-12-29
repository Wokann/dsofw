#include "wl_device.h"

void InitWlPeer(unsigned peer, const u16 *address);

unsigned FindWlPeer(const u16 *address)
{
#if FW_REGION == INTL && FW_INTL_VERSION < 3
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
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    struct WlPeer *peer;
    unsigned i;

    if (address[0] & 1)
        return 0;
    i = 1;
    if (WL_DEVICE->peerCount > 1) {
        peer = WL_DEVICE->settings.peers + 1;
        unsigned seen = 0;
        for (; i < WL_DEVICE->settings.peerLimit; i++, peer++) {
            if (peer->state) {
                if (WlAddressesEqual(peer->address, address))
                    return i;
                if (++seen >= WL_DEVICE->peerCount)
                    break;
            }
        }
    }
#endif

    return 0xff;
}

unsigned GetOrCreateWlPeer(const u16 *address)
{
#if FW_REGION == INTL && FW_INTL_VERSION < 3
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
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    struct WlSettings *settings = &WL_DEVICE->settings;
    struct WlPeer *peer;
    unsigned i, freeSlot, seen, shortest;

    if (address[0] & 1)
        return 0;
    i = 1;
    if (WL_DEVICE->peerCount > 1) {
        peer = settings->peers + 1;
        freeSlot = 0;
        seen = 0;
        for (; i < settings->peerLimit; i++, peer++) {
            if (peer->state) {
                if (WlAddressesEqual(peer->address, address))
                    return i;
                if (++seen >= WL_DEVICE->peerCount)
                    break;
            } else if (!freeSlot) {
                freeSlot = i;
            }
        }
        if (freeSlot)
            i = freeSlot;
    }
    /* Replace the eligible peer with the shortest lifetime. / 优先替换剩余寿命最短的空闲对端。 */
    if (i >= WL_DEVICE->settings.peerLimit) {
        unsigned capacity;

        peer = settings->peers;
        shortest = 0x10000;
        seen = 1;
        i = 0;
        capacity = settings->peerLimit;
        for (; seen < capacity; seen++) {
            if (peer[seen].state < 0x30 && !peer[seen].queued && shortest > peer[seen].lifetime) {
                shortest = peer[seen].lifetime;
                i = seen;
            }
        }
        if (!i)
            return 0xff;
    }
#endif

    InitWlPeer(i, address);
    return i;
}
