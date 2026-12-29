#include "wl_service_calls.h"
#include "wl_task_call.h"
#include "wl_fragment.h"

void CopyWlFragment(const void *src, void *dst, unsigned size);
int CountWlFragments(int value, int divisor);

void AppendWlFragment(struct WlRxHeader *rx, const struct WlFragmentKey *key)
{
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    #define RX_BUFFERS (WL_DEVICE->buffers)
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    struct WlBuffers *buffers = &WL_DEVICE->buffers;
#define RX_BUFFERS (*buffers)
#endif
    struct WlReassembly *slots = WL_DEVICE->fragments;
    struct WlRxFrame *frame;
    unsigned i, count, total;
    int skip, offset, size;

    rx->length -= WL_MAC_HEADER;
    for (i = 0; i < 3; i++) {
        struct WlReassembly *slot = &slots[i];

        if (slot->remaining && SAME_FRAGMENT_KEY(key, &slot->key)) {
        #if FW_REGION == INTL && FW_INTL_VERSION < 3
            skip = slot->key.control.value - key->control.value;
        #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
            skip = slots[i].key.control.value - key->control.value;
        #endif
            if (skip & 0x80000000)
                return;
            /* Ignore bytes already stored from an overlapping fragment.
             * 略过已合并的重复数据。 */
        #if FW_REGION == INTL && FW_INTL_VERSION < 3
            offset = skip * slot->fragmentSize;
        #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
            offset = skip * slots[i].fragmentSize;
        #endif
            size = rx->length - offset;
            if (!size || (size & 0x80000000))
                return;
            break;
        }
    }
    if (i == 3)
        return;
    frame = (struct WlRxFrame *)slots[i].message->data;
    total = frame->rx.length + size;
    if (total > WL_MAX_FRAGMENT_BODY) {
        FreeWlMessage(&RX_BUFFERS.events, (struct DriverMessage *)frame - 1);
        slots[i].remaining = 0;
        return;
    }
    CopyWlFragment(rx->data + offset, frame->rx.data + frame->rx.length, size + 1);
    frame->rx.length = total;
    count = CountWlFragments(rx->flags & 0xf0, 16);
    slots[i].key.control.bits.fragment += count - skip;
    WL_DEVICE->counters[WL_RX_FRAGMENT_COUNT] += count;
    if (rx->flags & 0x100)
        return;
    slots[i].remaining = 0;
    frame->rx.flags = (frame->rx.flags & ~0xf0) + 0x10;
    frame->rx.length += WL_MAC_HEADER;
    switch (frame->rx.flags & 15) {
    case 8:
        MoveWlMessage(&RX_BUFFERS.events, &RX_BUFFERS.queues[WL_RX_DATA],
                      (struct DriverMessage *)frame - 1);
        ScheduleWlTask(2, 6);
        break;
    case 0:
        MoveWlMessage(&RX_BUFFERS.events, &RX_BUFFERS.queues[WL_RX_MANAGEMENT],
                      (struct DriverMessage *)frame - 1);
        ScheduleWlTask(1, 7);
        break;
    default:
        FreeWlMessage(&RX_BUFFERS.events, (struct DriverMessage *)frame - 1);
        break;
    }
}
#undef RX_BUFFERS

void AgeWlFragments(void)
{
    struct WlReassembly *slots = WL_DEVICE->fragments;
    unsigned i;

    for (i = 0; i < 3; i++) {
        if (slots[i].remaining && !--slots[i].remaining)
            FreeWlMessage(&WL_DEVICE->buffers.events, slots[i].message);
    }
}
