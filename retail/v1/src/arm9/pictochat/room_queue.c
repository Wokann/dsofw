#include "room_network.h"

#if FW_REGION == INTL && FW_INTL_VERSION < 3
enum { QUEUE_SIZE = 32 };
#define QueueCapacity(q) QUEUE_SIZE

void InitRoomQueue(struct RoomQueue *queue, u32 stride)
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
#define QueueCapacity(q) ((q)->capacity)

void InitRoomQueue(struct RoomQueue *queue, u32 stride, u16 capacity)
#endif
{
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    const u16 capacity = QUEUE_SIZE;
#endif
    if (RoomAlloc)
        queue->data = RoomAlloc(capacity * stride, 4);
    queue->read = 0;
    queue->write = 0;
    queue->stride = stride;
#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    queue->capacity = capacity;
#endif
}

void FreeRoomQueue(struct RoomQueue *queue)
{
    if (RoomFree)
        RoomFree(queue->data);
    queue->data = 0;
}

int PushRoomQueue(struct RoomQueue *queue, const void *src, u32 size)
{
    u32 mask = Arm9DisableIrqReturnPriorMask();
    u16 next = (queue->write + 1) & (QueueCapacity(queue) - 1);

    /* Leave one slot empty to distinguish a full queue. / 保留一个空位，区分队满与队空。 */
    if (next == queue->read) {
        Arm9RestoreIrqMask(mask);
        return 0;
    }
    MI_CpuCopy8(src, queue->data + queue->stride * queue->write, size);
#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    CleanDataCacheRange(queue->data + queue->stride * queue->write, size);
#endif
    queue->write = next;
    Arm9RestoreIrqMask(mask);
    return 1;
}

int PopRoomQueue(struct RoomQueue *queue, void *dst, u32 size)
{
    u32 mask = Arm9DisableIrqReturnPriorMask();

    if (queue->write == queue->read) {
        Arm9RestoreIrqMask(mask);
        return 0;
    }
    MI_CpuCopy8(queue->data + queue->stride * queue->read, dst, size);
    queue->read = (queue->read + 1) & (QueueCapacity(queue) - 1);
    Arm9RestoreIrqMask(mask);
    return 1;
}

int RoomQueueEmpty(struct RoomQueue *queue)
{
    u32 mask = Arm9DisableIrqReturnPriorMask();
    int empty = queue->read == queue->write;

    Arm9RestoreIrqMask(mask);
    return empty;
}

void ResetRoomQueue(struct RoomQueue *queue)
{
    queue->read = 0;
    queue->write = 0;
}
