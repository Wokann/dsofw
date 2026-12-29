#include "frame_heap.h"

void ResetFrameHead(struct FrameHeap *heap)
{
    struct FrameState *state = &heap->state;

#if FW_REGION == INTL && FW_INTL_VERSION < 3
    state->head = heap->header.start;
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    heap->state.head = heap->header.start;
#endif
    state->mark = 0;
}
