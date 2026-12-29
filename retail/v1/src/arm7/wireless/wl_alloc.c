#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    #define AllocateRadioEvent Arm7AllocFromHeap
#endif

#include "wl_device.h"

void *AllocateRadioEvent(int arena, int heap, u32 size);

struct DriverMessage *AllocWlMessage(struct WlQueue *queue, u32 size)
{
    struct WlAllocator *allocator = &WL_DEVICE->buffers.allocator;
    struct DriverMessage *message;
    u32 total;

    /* The caller supplies the length after the queue links. / 参数长度不含队列头。 */
    if (!size)
        return 0;
    total = size + sizeof(message->header);
    /* V1 expects mode 0 (heap) or 1 (callbacks). / V1 只处理堆和回调两种分配模式。 */
    switch (allocator->mode) {
    case 0:
        message = AllocateRadioEvent(allocator->source.system.arena, allocator->source.system.heap, total);
        break;
    case 1:
    #if FW_REGION == INTL && FW_INTL_VERSION < 3
        message = (void *)RadioCallViaR1(total, (RadioCallbackEntry)allocator->source.custom.alloc);
    #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
        message = allocator->source.custom.alloc(total);
    #endif
        break;
    }
    if (message) {
        message->header.link.tag = WL_MESSAGE_TAG;
        message->header.link.queue = 0;
        AppendWlMessage(queue, message);
        return message;
    }
    return 0;
}
