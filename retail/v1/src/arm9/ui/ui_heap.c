#include "heap.h"

struct ExpHeap *UiHeap;

#define UI_HEAP_START 0x02004000UL
#define UI_HEAP_END   0x02180000UL

void InitUiHeap(void)
{
    if (!UiHeap)
        UiHeap = CreateExpHeap((void *)UI_HEAP_START, UI_HEAP_END - UI_HEAP_START, 0);
}

void *AllocUiMemory(int size)
{
    return AllocExpHeapBlock(UiHeap, size, 4);
}

void *AllocAlignedUiMemory(int size, int alignment)
{
    return AllocExpHeapBlock(UiHeap, size, alignment);
}

void FreeUiMemory(void *block)
{
    FreeExpHeapBlock(UiHeap, block);
}
