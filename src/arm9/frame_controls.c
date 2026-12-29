#include "frame_heap.h"

static void ResetFrameTail(struct FrameHeap *heap)
{
    struct FrameMark *mark;
    struct FrameState *state = &heap->state;

    /* A later restore must not revive allocations from the discarded tail.
     * 同步所有保存点，避免恢复时重新占用已释放的尾部空间。 */
    for (mark = state->mark; mark; mark = mark->previous)
        mark->tail = heap->header.end;
    state->tail = heap->header.end;
}

struct FrameHeap *CreateFrameHeap(void *base, u32 size, u16 flags)
{
    u8 *end = ALIGN_DOWN(size + (u32)base, 4);
    u8 *start = ALIGN_UP(base, 4);

    if (start > end || (u32)(end - start) < sizeof(struct FrameHeap))
        return 0;
    return InitFrameHeap((struct FrameHeap *)start, end, flags);
}

void DestroyFrameHeap(struct FrameHeap *heap)
{
    UnregisterHeap(&heap->header);
}

void *AllocFrameHeapBlock(struct FrameHeap *heap, u32 size, int alignment)
{
    struct FrameState *state = &heap->state;

    if (!size)
        size = 1;
    size = (size + 3) & ~3;
    if (alignment >= 0)
        return AllocFrameHead(state, size, alignment);
    return AllocFrameTail(state, size, -alignment);
}

void ResetFrameHeap(struct FrameHeap *heap, int ends)
{
    if (ends & FRAME_HEAD)
        ResetFrameHead(heap);
    if (ends & FRAME_TAIL)
        ResetFrameTail(heap);
}
