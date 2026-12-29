#include "heap.h"

int HeapListInitialized;
struct LinkedList RootHeaps;

static struct LinkedList *GetHeapList(struct HeapHeader *heap);
static struct HeapHeader *FindContainingHeap(struct LinkedList *list, void *address);

static struct HeapHeader *FindContainingHeap(struct LinkedList *list, void *address)
{
    struct HeapHeader *heap;

    /* Register nested heaps under the innermost owner of their header.
     * 嵌套堆挂在包含其堆头的最内层父堆下。 */
    for (heap = NextListItem(list, 0); heap; heap = NextListItem(list, heap)) {
        if (heap->start <= (u8 *)address && (u8 *)address < heap->end) {
            struct HeapHeader *child = FindContainingHeap(&heap->children, address);

            return child ? child : heap;
        }
    }
    return 0;
}

static struct LinkedList *GetHeapList(struct HeapHeader *heap)
{
    struct LinkedList *list = &RootHeaps;
    struct HeapHeader *parent = FindContainingHeap(list, heap);

    if (parent)
        list = &parent->children;
    return list;
}

void RegisterHeap(struct HeapHeader *heap, u32 signature, void *start, void *end, u16 flags)
{
    heap->signature = signature;
    heap->start = start;
    heap->end = end;
    heap->attributes = 0;

#if FW_REGION == INTL && FW_INTL_VERSION < 3
    heap->attributes &= ~0xff;
    heap->attributes |= flags & 0xff;
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    heap->attributes = (unsigned)heap->attributes & ~0xff;
    heap->attributes = (unsigned)heap->attributes | (flags & 0xff);
#endif

    InitLinkedList(&heap->children, sizeof(heap->signature));
    if (!HeapListInitialized) {
        InitLinkedList(&RootHeaps, sizeof(heap->signature));
        HeapListInitialized = 1;
    }
    AppendListItem(GetHeapList(heap), heap);
}

void UnregisterHeap(struct HeapHeader *heap)
{
    RemoveListItem(GetHeapList(heap), heap);
}
