#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    #define FreeRadioHeapBlock Arm7FreeToHeap
#endif

#include "wl_device.h"

void FreeRadioHeapBlock(int arena, int heap, void *block);

int FreeWlMessage(struct WlQueue *queue, struct DriverMessage *message)
{
    struct WlAllocator *allocator = &WL_DEVICE->buffers.allocator;
    int result;

    if (message->header.link.tag != WL_MESSAGE_TAG)
        return 1;
    result = RemoveWlMessage(queue, message);
    if (!result) {
        switch (allocator->mode) {
        case 0:
            FreeRadioHeapBlock(allocator->source.system.arena, allocator->source.system.heap, message);
            break;
        case 1:
        #if FW_REGION == INTL && FW_INTL_VERSION < 3
            RadioCallViaR1((u32)message, (RadioCallbackEntry)allocator->source.custom.free);
        #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
            allocator->source.custom.free(message);
        #endif
            break;
        }
    }
    return result;
}
