#include "heap.h"

enum {
    EXP_SIGNATURE = 0x45585048,
    BLOCK_FREE = 0x4652,
    BLOCK_USED = 0x5544,
    BEST_FIT = 1
};

/* Attributes hold the group (0–7), leading padding (8–14) and direction (15).
 * 属性位依次记录组号、块头前的对齐空隙和分配方向。 */
struct HeapBlock {
    u16 tag, attributes;
    u32 size;
    struct HeapBlock *prev, *next;
};

struct HeapList {
    struct HeapBlock *head, *tail;
};

struct ExpState {
    struct HeapList free, used;
    u16 group, options;
};

struct ExpHeap {
    struct HeapHeader header;
    struct ExpState state;
};

struct BlockRange {
    u8 *start, *end;
};

static inline u8 *BlockEnd(struct HeapBlock *block)
{
    return (u8 *)(block->size + (u32)(block + 1));
}

static int CoalesceFreeBlock(struct ExpState *state, const struct BlockRange *range);
static void *AllocExpHeapFromTail(struct ExpHeap *heap, u32 size, int alignment);
static void *AllocExpHeapFromHead(struct ExpHeap *heap, u32 size, int alignment);
static void *SplitExpHeapBlock(struct ExpState *state, struct HeapBlock *block, u8 *ptr,
                               u32 size, u16 fromTail);
static struct ExpHeap *InitExpHeap(struct ExpHeap *heap, void *end, u16 flags);
static struct HeapBlock *InitHeapBlock(const struct BlockRange *range, u16 tag);
static struct HeapBlock *InsertHeapBlock(struct HeapList *list, struct HeapBlock *block,
                                         struct HeapBlock *prev);
static struct HeapBlock *UnlinkHeapBlock(struct HeapList *list, struct HeapBlock *block);
static void GetHeapBlockRange(struct BlockRange *range, struct HeapBlock *block);

static void GetHeapBlockRange(struct BlockRange *range, struct HeapBlock *block)
{
    u16 offset = (u16)((block->attributes >> 8) & 0x7f);

    range->start = (u8 *)block - offset;
    range->end = BlockEnd(block);
}

static struct HeapBlock *UnlinkHeapBlock(struct HeapList *list, struct HeapBlock *block)
{
    struct HeapBlock *prev = block->prev;
    struct HeapBlock *next = block->next;

    if (prev)
        prev->next = next;
    else
        list->head = next;
    if (next)
        next->prev = prev;
    else
        list->tail = prev;
    return prev;
}

static struct HeapBlock *InsertHeapBlock(struct HeapList *list, struct HeapBlock *block,
                                         struct HeapBlock *prev)
{
    struct HeapBlock *next;

    block->prev = prev;
    if (prev) {
        next = prev->next;
        prev->next = block;
    } else {
        next = list->head;
        list->head = block;
    }
    block->next = next;
    if (next)
        next->prev = block;
    else
        list->tail = block;
    return block;
}

static struct HeapBlock *InitHeapBlock(const struct BlockRange *range, u16 tag)
{
    struct HeapBlock *block = (struct HeapBlock *)range->start;

    block->tag = tag;
    block->attributes = 0;
    block->size = range->end - (u8 *)(block + 1);
    block->prev = 0;
    block->next = 0;
    return block;
}

static struct ExpHeap *InitExpHeap(struct ExpHeap *heap, void *end, u16 flags)
{
    struct ExpState *state = &heap->state;
    struct BlockRange range;

    RegisterHeap(&heap->header, EXP_SIGNATURE, state + 1, end, flags);
    state->group = 0;
    state->options = 0;

#if FW_REGION == INTL && FW_INTL_VERSION < 3
    state->options &= ~BEST_FIT;
    range.start = heap->header.start;
    range.end = heap->header.end;
    struct HeapBlock *block = InitHeapBlock(&range, BLOCK_FREE);
    state->free.head = block;
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    state->options = state->options & ~BEST_FIT;
    range.start = heap->header.start;
    range.end = heap->header.end;
    struct HeapBlock *block = InitHeapBlock(&range, BLOCK_FREE);
    heap->state.free.head = block;
#endif

    state->free.tail = block;
    state->used.head = 0;
    state->used.tail = 0;
    return heap;
}

static void *SplitExpHeapBlock(struct ExpState *state, struct HeapBlock *block, u8 *ptr,
                               u32 size, u16 fromTail)
{
    struct BlockRange left, right, used;
    struct HeapBlock *prev, *allocated;
    u8 *header;

    GetHeapBlockRange(&left, block);
    right.end = left.end;
    right.start = (u8 *)(size + (u32)ptr);
    header = ptr - sizeof(struct HeapBlock);
    left.end = header;
    prev = UnlinkHeapBlock(&state->free, block);
    /* Keep fragments smaller than a block header inside the allocation.
     * 两端不足一个块头的余量并入本次分配，释放时一并收回。 */
    if ((u32)(left.end - left.start) < sizeof(struct HeapBlock))
        left.end = left.start;
    else
        prev = InsertHeapBlock(&state->free, InitHeapBlock(&left, BLOCK_FREE), prev);
    if ((u32)(right.end - right.start) < sizeof(struct HeapBlock))
        right.start = right.end;
    else
        InsertHeapBlock(&state->free, InitHeapBlock(&right, BLOCK_FREE), prev);
    ClearAllocation(state, left.end, right.start - left.end);
    used.start = header;
    used.end = right.start;
    allocated = InitHeapBlock(&used, BLOCK_USED);

#if FW_REGION == INTL && FW_INTL_VERSION < 3
    allocated->attributes &= ~0x8000;
    allocated->attributes |= (fromTail & 1) << 15;
    u32 offset = (u8 *)allocated - left.end;
    allocated->attributes &= ~0x7f00;
    allocated->attributes |= ((u16)offset & 0x7f) << 8;
    u32 group = state->group & 0xff;
    allocated->attributes &= ~0xff;
    allocated->attributes |= group;
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    allocated->attributes = allocated->attributes & ~0x8000;
    allocated->attributes = allocated->attributes | ((fromTail & 1) << 15);
    u32 offset = (u8 *)allocated - left.end;
    allocated->attributes = allocated->attributes & ~0x7f00;
    allocated->attributes = allocated->attributes | (((u16)offset & 0x7f) << 8);
    u32 group = state->group & 0xff;
    allocated->attributes = allocated->attributes & ~0xff;
    allocated->attributes = allocated->attributes | group;
#endif

    InsertHeapBlock(&state->used, allocated, state->used.tail);
    return ptr;
}

static void *AllocExpHeapFromHead(struct ExpHeap *heap, u32 size, int alignment)
{
    struct HeapBlock *block, *best;
    u32 limit;
    u8 *address;
    struct ExpState *state = &heap->state;
    int first = !(u16)(state->options & BEST_FIT);

    best = 0;
    limit = ~0UL;
    address = 0;

    for (block = state->free.head; block; block = block->next) {
        u8 *start = (u8 *)(block + 1);
        u8 *ptr = ALIGN_UP(start, alignment);

        if (block->size >= size + (ptr - start) && limit > block->size) {
            best = block;
            limit = block->size;
            address = ptr;
            if (first || block->size == size)
                break;
        }
    }
    if (best)
        return SplitExpHeapBlock(state, best, address, size, 0);
    return 0;
}

static void *AllocExpHeapFromTail(struct ExpHeap *heap, u32 size, int alignment)
{
    struct HeapBlock *block, *best;
    u32 limit;
    u8 *address;
    struct ExpState *state = &heap->state;
    int first = !(u16)(state->options & BEST_FIT);

    best = 0;
    limit = ~0UL;
    address = 0;

    for (block = state->free.tail; block; block = block->prev) {
        u8 *start = (u8 *)(block + 1);
        u8 *ptr = ALIGN_DOWN(block->size + (u32)start - size, alignment);

        if (ptr - start >= 0 && limit > block->size) {
            best = block;
            limit = block->size;
            address = ptr;
            if (first || block->size == size)
                break;
        }
    }
    if (best)
        return SplitExpHeapBlock(state, best, address, size, 1);
    return 0;
}

static int CoalesceFreeBlock(struct ExpState *state, const struct BlockRange *range)
{
    struct HeapBlock *prev = 0, *block;
    struct BlockRange merged = *range;

    for (block = state->free.head; block; block = block->next) {
        if ((u8 *)block < range->start) {
            prev = block;
        } else {
            if ((u8 *)block == range->end) {
                merged.end = BlockEnd(block);
                UnlinkHeapBlock(&state->free, block);
            }
            break;
        }
    }
    if (prev && BlockEnd(prev) == range->start) {
        merged.start = (u8 *)prev;
        prev = UnlinkHeapBlock(&state->free, prev);
    }
    if ((u32)(merged.end - merged.start) < sizeof(struct HeapBlock))
        return 0;
    InsertHeapBlock(&state->free, InitHeapBlock(&merged, BLOCK_FREE), prev);
    return 1;
}

struct ExpHeap *CreateExpHeap(void *base, u32 size, u16 flags)
{
    u8 *end = ALIGN_DOWN(size + (u32)base, 4);
    u8 *start = ALIGN_UP(base, 4);

    if (start > end || (u32)(end - start) < sizeof(struct ExpHeap) + sizeof(struct HeapBlock) + 4)
        return 0;
    return InitExpHeap((struct ExpHeap *)start, end, flags);
}

void *AllocExpHeapBlock(struct ExpHeap *heap, u32 size, int alignment)
{
    if (!size)
        size = 1;
    size = (size + 3) & ~3;
    if (alignment >= 0)
        return AllocExpHeapFromHead(heap, size, alignment);
    return AllocExpHeapFromTail(heap, size, -alignment);
}

void FreeExpHeapBlock(struct ExpHeap *heap, void *ptr)
{
    struct ExpState *state = &heap->state;
    struct HeapBlock *block = (struct HeapBlock *)ptr - 1;
    struct BlockRange range;

    GetHeapBlockRange(&range, block);
    UnlinkHeapBlock(&state->used, block);
    CoalesceFreeBlock(state, &range);
}
