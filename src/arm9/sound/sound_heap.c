#include "sound_heap.h"

struct SoundAlloc {
    struct ListNode link;
    u32 size;
    SoundDispose dispose;
    u32 arg1, arg2;
    u32 padding[2];
};

struct SoundSection {
    struct LinkedList blocks;
    struct ListNode link;
};

struct SoundHeap {
    struct FrameHeap *frame;
    struct LinkedList sections;
};

int SubmitRequests(int wait);
void WaitForRequest(u32 tag);
u32 GetRequestTag(void);

static void FlushSoundRequests(void);
static int AddSoundSection(struct SoundHeap *heap);
static int InitSoundHeap(struct SoundHeap *heap, struct FrameHeap *frame);
static void InitSoundSection(struct SoundSection *section);
static void ClearSoundHeap(struct SoundHeap *heap);

struct SoundHeap *CreateSoundHeap(void *base, u32 size)
{
    u8 *end = (u8 *)base + size;
    struct SoundHeap *heap = (struct SoundHeap *)ALIGN_UP(base, 4);
    struct FrameHeap *frame;

    if ((u8 *)heap > end)
        return 0;
    size = end - (u8 *)heap;
    if (size < sizeof(*heap))
        return 0;
    frame = CreateFrameHeap(heap + 1, size - sizeof(*heap), 0);
    if (!frame)
        return 0;
    if (!InitSoundHeap(heap, frame)) {
        DestroyFrameHeap(frame);
        return 0;
    }
    return heap;
}

void DestroySoundHeap(struct SoundHeap *heap)
{
    ClearSoundHeap(heap);
    DestroyFrameHeap(heap->frame);
}

static void ClearSoundHeap(struct SoundHeap *heap)
{
    struct SoundSection *section;

    /* Dispose in reverse allocation order before resetting the backing heap.
     * 先按分配顺序逆序调用释放回调，再重置底层双端堆。 */
    while ((section = PreviousListItem(&heap->sections, 0)) != 0) {
        struct SoundAlloc *block;

        for (block = PreviousListItem(&section->blocks, 0); block;
             block = PreviousListItem(&section->blocks, block)) {
            if (block->dispose)
                block->dispose(block + 1, block->size, block->arg1, block->arg2);
        }
        RemoveListItem(&heap->sections, section);
    }
    ResetFrameHeap(heap->frame, FRAME_HEAD | FRAME_TAIL);
    FlushSoundRequests();
    AddSoundSection(heap);
}

void *AllocSoundMemory(struct SoundHeap *heap, u32 size, SoundDispose dispose, u32 arg1, u32 arg2)
{
    struct SoundAlloc *block = AllocFrameHeapBlock(heap->frame, ((size + 31) & ~31) + sizeof(*block), 32);
    struct SoundSection *section;

    if (!block)
        return 0;
    section = PreviousListItem(&heap->sections, 0);
    block->size = size;
    block->dispose = dispose;
    block->arg1 = arg1;
    block->arg2 = arg2;
    AppendListItem(&section->blocks, block);
    return block + 1;
}

static void InitSoundSection(struct SoundSection *section)
{
    InitLinkedList(&section->blocks, 0);
}

static int InitSoundHeap(struct SoundHeap *heap, struct FrameHeap *frame)
{
    InitLinkedList(&heap->sections, sizeof(struct LinkedList));
    heap->frame = frame;
    if (AddSoundSection(heap))
        return 1;
    return 0;
}

static int AddSoundSection(struct SoundHeap *heap)
{
    struct SoundSection *section = AllocFrameHeapBlock(heap->frame, sizeof(*section), 4);

    if (!section)
        return 0;
    InitSoundSection(section);
    AppendListItem(&heap->sections, section);
    return 1;
}

static void FlushSoundRequests(void)
{
    u32 tag = GetRequestTag();

    SubmitRequests(1);
    WaitForRequest(tag);
}
