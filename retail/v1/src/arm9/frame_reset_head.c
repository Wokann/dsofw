#include "frame_heap.h"

void ResetFrameHead(struct FrameHeap *heap)
{
    struct FrameState *state = &heap->state;

    state->head = heap->header.start;
    state->mark = 0;
}
