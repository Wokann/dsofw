#include "wl_service_calls.h"
#include "wl_device.h"

void *AllocateRadioEvent(int arena, int heap, u32 size);
void DrainWlQueue(struct WlQueue *queue);

void InitWlBuffers(const struct WlAllocator *allocator)
{
    struct WlBuffers *buffers = &WL_DEVICE->buffers;
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    buffers->allocator.mode = allocator->mode;
    buffers->allocator.source.words[0] = allocator->source.words[0];
    buffers->allocator.source.words[1] = allocator->source.words[1];
    switch (buffers->allocator.mode) {
    case 0:
        WL_DEVICE->link.gameInfo = AllocateRadioEvent(buffers->allocator.source.system.arena,
                                                buffers->allocator.source.system.heap, 129);
        break;
    case 1:
        WL_DEVICE->link.gameInfo = (void *)RadioCallViaR1(129, (RadioCallbackEntry)buffers->allocator.source.custom.alloc);
        break;
    }
    WL_DEVICE->link.gameInfoSize = 0;
    WL_DEVICE->link.gameInfoChanged = 0;
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    struct WlLink *link = &WL_DEVICE->link;

    buffers->allocator.mode = allocator->mode;
    buffers->allocator.source.words[0] = allocator->source.words[0];
    buffers->allocator.source.words[1] = allocator->source.words[1];
#endif
    InitWlQueue(&buffers->events, 2);
    InitWlQueue(&buffers->queues[0], 3);
    InitWlQueue(&buffers->queues[1], 4);
    InitWlQueue(&buffers->queues[2], 5);
    InitWlQueue(&buffers->queues[3], 6);
    InitWlQueue(&buffers->queues[4], 7);
    InitWlQueue(&buffers->queues[5], 8);
    InitWlQueue(&buffers->queues[6], 9);
    InitWlQueue(&buffers->queues[7], 10);
    InitWlQueue(&buffers->replies, 11);
    InitWlQueue(&buffers->requests, 12);
#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    /* The event queue owns the game info buffer. / 游戏信息缓冲区由事件队列管理。 */
    link->gameInfo = (u8 *)&AllocWlMessage(&buffers->events, 129)->operation;
    link->gameInfoSize = 0;
    link->gameInfoChanged = 0;
#endif
}

void ResetWlBuffers(void)
{
    struct WlBuffers *buffers = &WL_DEVICE->buffers;

    /* Leave events and both service queues intact. / 保留事件、回复及请求队列。 */
    DrainWlQueue(&buffers->queues[0]);
    DrainWlQueue(&buffers->queues[1]);
    DrainWlQueue(&buffers->queues[2]);
    DrainWlQueue(&buffers->queues[3]);
    DrainWlQueue(&buffers->queues[4]);
    DrainWlQueue(&buffers->queues[5]);
    DrainWlQueue(&buffers->queues[6]);
    DrainWlQueue(&buffers->queues[7]);
}

void DrainWlQueue(struct WlQueue *queue);
