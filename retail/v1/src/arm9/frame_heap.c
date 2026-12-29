#include "frame_heap.h"

struct FrameHeap *InitFrameHeap(struct FrameHeap *heap, void *end, u16 flags)
{
    struct FrameState *state = &heap->state;

    RegisterHeap(&heap->header, FRAME_SIGNATURE, state + 1, end, flags);
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    state->head = heap->header.start;
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    heap->state.head = heap->header.start;
#endif
    state->tail = heap->header.end;
    state->mark = 0;
    return heap;
}

void *AllocFrameHead(struct FrameState *state, u32 size, int alignment)
{
    u8 *block = ALIGN_UP(state->head, alignment);
    u8 *end = (u8 *)(size + (u32)block);

    if (end > state->tail)
        return 0;
    ClearAllocation(state, state->head, end - state->head);
    state->head = end;
    return block;
}

void *AllocFrameTail(struct FrameState *state, u32 size, int alignment)
{
    u8 *block = ALIGN_DOWN(state->tail - size, alignment);

    if (block < state->head)
        return 0;
    ClearAllocation(state, block, state->tail - block);
    state->tail = block;
    return block;
}
