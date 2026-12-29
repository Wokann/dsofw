#include "wl_service_calls.h"
#include "wl_fragment.h"

int CountWlRetryFragments(int value, int divisor);
void CopyWlRetryData(const void *src, void *dst, unsigned size);
void CopyWlFragmentKey(const void *src, void *dst, unsigned size);
void CopyWlFirstFrame(const void *src, void *dst, unsigned size);
void WaitWlFragmentDma(unsigned channel);
int CountWlFirstFragments(int value, int divisor);
unsigned WlFragmentSize(unsigned value, unsigned divisor);

void BeginWlReassembly(struct WlRxHeader *rx, const struct WlFragmentKey *key)
{
    struct WlReassembly *slots = WL_DEVICE->fragments;
    struct DriverMessage *message;
    struct WlRxFrame *frame;
    unsigned i, freeSlot = -1, count;

    for (i = 0; i < 3; i++) {
        struct WlReassembly *slot = &slots[i];

        if (slot->remaining) {
            if (SAME_FRAGMENT_KEY(key, &slot->key)) {
                int delta, size;

                /* A repeated first fragment can extend the same frame.
                 * 重复收到首片时，仅追加尚未保存的部分。 */
                count = CountWlRetryFragments(rx->flags & 0xf0, 16);
                delta = count - slot->key.control.bits.fragment;
                if (!delta || (delta & 0x80000000))
                    return;
                frame = (struct WlRxFrame *)slots[i].message->data;
                size = rx->length - frame->rx.length - WL_MAC_HEADER;
                if (!size || (size & 0x80000000))
                    return;
                CopyWlRetryData(rx->data + frame->rx.length,
                                frame->rx.data + frame->rx.length, size);
                frame->rx.length += size;
                slot->key.control.bits.fragment = count;
                WL_DEVICE->counters[WL_RX_FRAGMENT_COUNT] += count;
                return;
            }
        } else {
            freeSlot = i;
        }
    }
    if (freeSlot == -1)
        return;
    message = AllocWlMessage(&WL_DEVICE->buffers.events, 0x622);
    if (message) {
        CopyWlFragmentKey(key, &slots[freeSlot].key, sizeof(*key));
        slots[freeSlot].remaining = WL_REASSEMBLY_TICKS;
        slots[freeSlot].message = message;
        frame = (struct WlRxFrame *)message->data;
        CopyWlFirstFrame(rx, &frame->rx, rx->length + 12);
        WaitWlFragmentDma(WL_DEVICE->dmaChannel);
        count = CountWlFirstFragments(frame->rx.flags & 0xf0, 16);
        slots[freeSlot].key.control.bits.fragment = count;
        WL_DEVICE->counters[WL_RX_FRAGMENT_COUNT] += count;
        frame->rx.length = rx->length - WL_MAC_HEADER;
        slots[freeSlot].fragmentSize = WlFragmentSize(frame->rx.length, count);
    } else {
        FlagWlError(4);
    }
}
