#ifndef FRAME_HEAP_H
#define FRAME_HEAP_H

#include "heap.h"

enum { FRAME_SIGNATURE = 0x46524d48 };

struct FrameMark {
    u32 tag;
    u8 *head, *tail;
    struct FrameMark *previous;
};

struct FrameState {
    u8 *head, *tail;
    struct FrameMark *mark;
};

struct FrameHeap {
    struct HeapHeader header;
    struct FrameState state;
};

void ResetFrameHead(struct FrameHeap *heap);
void *AllocFrameTail(struct FrameState *state, u32 size, int alignment);
void *AllocFrameHead(struct FrameState *state, u32 size, int alignment);
struct FrameHeap *InitFrameHeap(struct FrameHeap *heap, void *end, u16 flags);

#endif
