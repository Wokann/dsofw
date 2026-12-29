#include "arm7_thread.h"

enum { BLOCK_ALIGNMENT = 32, MIN_REMAINDER = 64 };

struct HeapBlock {
    struct HeapBlock *prev, *next;
    int size;
};

struct Heap {
    int size;
    struct HeapBlock *free, *allocated;
};

struct HeapArena {
    int current, count;
    void *start, *end;
    struct Heap *heaps;
};

struct HeapArena *Arm7HeapArenas[9];

#define ALIGN_UP(x) (((u32)(x) + BLOCK_ALIGNMENT - 1) & ~(BLOCK_ALIGNMENT - 1))
#define ALIGN_DOWN(x) ((u32)(x) & ~(BLOCK_ALIGNMENT - 1))

static struct HeapBlock *PrependBlock(struct HeapBlock *head, struct HeapBlock *block)
{
    block->next = head;
    block->prev = 0;
    if (head)
        head->prev = block;
    return block;
}

static struct HeapBlock *UnlinkBlock(struct HeapBlock *head, struct HeapBlock *block)
{
    if (block->next)
        block->next->prev = block->prev;
    if (!block->prev)
        return block->next;
    block->prev->next = block->next;
    return head;
}

static struct HeapBlock *InsertFreeBlock(struct HeapBlock *head, struct HeapBlock *block)
{
    struct HeapBlock *prev, *next;

    next = head;
    prev = 0;

    /* Insert by address and merge with either neighbour. / 按地址插入，合并相邻空闲块。 */
    while (next) {
        if ((u32)block <= (u32)next)
            break;
        prev = next;
        next = next->next;
    }
    block->next = next;
    block->prev = prev;
    if (next) {
        next->prev = block;
        if ((u8 *)block + block->size == (u8 *)next) {
            block->size += next->size;
            next = next->next;
            block->next = next;
            if (next)
                next->prev = block;
        }
    }
    if (prev) {
        prev->next = block;
        if ((u8 *)prev + prev->size == (u8 *)block) {
            prev->size += block->size;
            prev->next = next;
            if (next)
                next->prev = prev;
        }
    } else {
        head = block;
    }
    return head;
}

void *Arm7AllocFromHeap(int id, int index, int size)
{
    u32 mask = Arm7DisableIrq();
    struct HeapArena *arena = Arm7HeapArenas[id];
    struct Heap *heap;
    struct HeapBlock *block;
    u32 remaining;

    if (!arena) {
        Arm7RestoreIrq(mask);
        return 0;
    }
    if (index < 0)
        index = arena->current;
    heap = &arena->heaps[index];
    size = ALIGN_UP(size + BLOCK_ALIGNMENT);
    for (block = heap->free; block; block = block->next) {
        if (size <= block->size)
            break;
    }
    if (!block) {
        Arm7RestoreIrq(mask);
        return 0;
    }
    /* A tail needs room for a header and one aligned payload. / 余块至少容纳块头和一份对齐数据。 */
    remaining = block->size - size;
    if (remaining < MIN_REMAINDER) {
        heap->free = UnlinkBlock(heap->free, block);
    } else {
        struct HeapBlock *tail;
        block->size = size;
        tail = (struct HeapBlock *)((u8 *)block + size);
        tail->size = remaining;
        tail->prev = block->prev;
        tail->next = block->next;
        if (tail->next)
            tail->next->prev = tail;
        if (tail->prev)
            tail->prev->next = tail;
        else
            heap->free = tail;
    }
    heap->allocated = PrependBlock(heap->allocated, block);
    Arm7RestoreIrq(mask);
    return (u8 *)block + BLOCK_ALIGNMENT;
}

void Arm7FreeToHeap(int id, int index, void *ptr)
{
    u32 mask = Arm7DisableIrq();
    struct HeapArena *arena = Arm7HeapArenas[id];
    struct Heap *heap;
    struct HeapBlock *block;

    if (index < 0)
        index = arena->current;
    block = (struct HeapBlock *)((u8 *)ptr - BLOCK_ALIGNMENT);
    heap = &arena->heaps[index];
    heap->allocated = UnlinkBlock(heap->allocated, block);
    heap->free = InsertFreeBlock(heap->free, block);
    Arm7RestoreIrq(mask);
}

int Arm7SetCurrentHeap(int id, int index)
{
    u32 mask = Arm7DisableIrq();
    struct HeapArena *arena = Arm7HeapArenas[id];

    /* Return the previous heap index. / 返回切换前的堆编号。 */
    id = arena->current;
    arena->current = index;
    Arm7RestoreIrq(mask);
    return id;
}

void *Arm7InitHeapArena(int id, void *start, void *end, int count)
{
    u32 mask = Arm7DisableIrq();
    struct HeapArena *arena = start;
    u32 size;
    int i;

    Arm7HeapArenas[id] = arena;
    size = sizeof(struct Heap) * count;
    arena->heaps = (struct Heap *)(arena + 1);
    arena->count = count;
    for (i = 0; i < arena->count; i++) {
        struct Heap *heap = &arena->heaps[i];
        heap->size = -1;
        heap->free = heap->allocated = 0;
    }
    arena->current = -1;
    arena->start = (void *)ALIGN_UP((u8 *)arena->heaps + size);
    arena->end = (void *)ALIGN_DOWN(end);
    Arm7RestoreIrq(mask);
    return arena->start;
}

int Arm7CreateHeap(int id, void *start, void *end)
{
    u32 mask = Arm7DisableIrq();
    struct HeapArena *arena = Arm7HeapArenas[id];
    int i, count;

    start = (void *)ALIGN_UP(start);
    end = (void *)ALIGN_DOWN(end);
    i = 0;
    count = arena->count;
    for (; i < count; i++) {
        struct Heap *heap = &arena->heaps[i];
        if (heap->size < 0) {
            struct HeapBlock *block = start;
            heap->size = (u8 *)end - (u8 *)start;
            block->prev = 0;
            block->next = 0;
            block->size = heap->size;
            heap->free = block;
            heap->allocated = 0;
            Arm7RestoreIrq(mask);
            return i;
        }
    }
    Arm7RestoreIrq(mask);
    return -1;
}
