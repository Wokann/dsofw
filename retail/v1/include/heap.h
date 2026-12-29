#ifndef HEAP_H
#define HEAP_H

#include "nitro/mi.h"
#include "types.h"
#include "linked_list.h"

struct HeapHeader {
    u32 signature;
    struct ListNode link;
    struct LinkedList children;
    u8 *start, *end;
    u32 attributes;
};

struct ExpHeap;
struct FrameHeap;

struct ExpHeap *CreateExpHeap(void *base, u32 size, u16 flags);
void *AllocExpHeapBlock(struct ExpHeap *heap, u32 size, int alignment);
void FreeExpHeapBlock(struct ExpHeap *heap, void *ptr);

struct FrameHeap *CreateFrameHeap(void *base, u32 size, u16 flags);
void *AllocFrameHeapBlock(struct FrameHeap *heap, u32 size, int alignment);
void ResetFrameHeap(struct FrameHeap *heap, int ends);
void DestroyFrameHeap(struct FrameHeap *heap);

enum { HEAP_CLEAR = 1 };
enum { FRAME_HEAD = 1, FRAME_TAIL = 2 };

#define ALIGN_UP(p, a) ((u8 *)((((a) - 1) + (u32)(p)) & ~((a) - 1)))
#define ALIGN_DOWN(p, a) ((u8 *)((u32)(p) & ~((a) - 1)))

void RegisterHeap(struct HeapHeader *heap, u32 signature, void *start, void *end, u16 flags);
void UnregisterHeap(struct HeapHeader *heap);

static inline void ClearAllocation(void *state, void *start, u32 size)
{
    struct HeapHeader *heap = (struct HeapHeader *)state - 1;
    u16 flags = (u16)(heap->attributes & 0xff);

    if (flags & HEAP_CLEAR) {
        volatile u32 zero = 0;

        MIi_CpuClear32(zero, start, size);
    }
}

#endif
