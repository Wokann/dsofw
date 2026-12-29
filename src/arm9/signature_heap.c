#include "signature_heap.h"

u32 SignatureHeap[HEAP_WORDS];

void InitSignatureHeap(void)
{
    u32 *end = HEAP_END;
    u32 *start = SignatureHeap;
    u32 count = ((u32)end - (u32)start) >> 2;

    start[0] = count;
    start[1] = BLOCK_FREE;
    end[-1] = count;
    end[-2] = BLOCK_FREE;
}

void *AllocSignatureBlock(int bytes)
{
    u32 size, count, tag;
    u32 *next;
    u32 *start = SignatureHeap;
    u32 *end = HEAP_END;

    if (!bytes)
        return 0;
    if (bytes < 16)
        bytes = 16;
    /* Include both boundary tags and leave at least eight words for the next block.
     * 块长包含首尾标记，分割后至少给下一个块留八个字。 */
    size = (((u32)bytes + 3) & ~3UL) / 4 + 4;
    for (;;) {
        if (start >= end) {
            start = 0;
            break;
        }
        count = start[0];
        if (start[1] == BLOCK_USED) {
            start += count;
            continue;
        }
        if (count >= size + 8)
            break;
        start += count;
    }
    if (!start)
        return 0;

    count = start[0];
    tag = start[1];
    start[0] = size;
    start[1] = BLOCK_USED;
    next = start + start[0];
    next[-1] = size;
    next[-2] = BLOCK_USED;

    if (next < end) {
        count -= size;
        next[0] = count;
        next[1] = tag;
        next += next[0];
        next[-1] = count;
        next[-2] = tag;
    }

    FillSignatureBytes(start + 2, 0, (size - 4) * 4);
    return start + 2;
}

void FreeSignatureBlock(void *data)
{
    /* Block edges mirror size and tag. Coalesce adjacent free blocks.
     * 块首尾各有长度和标记，释放时与相邻空闲块合并。 */
    if (data) {
        volatile u32 *start = (u32 *)data - 2;
        volatile u32 *end = start + start[0];
        u32 size = start[0];

        if (start[0] != end[-1] || start[1] != end[-2])
            return;
        if (start != SignatureHeap) {
            volatile u32 *prev = start - start[-1];

            if (prev[1] == BLOCK_FREE) {
                size += prev[0];
                start = prev;
            }
        }
        if (end != HEAP_END) {
            volatile u32 *next = end + end[0];

            if (next[-2] == BLOCK_FREE) {
                size += next[-1];
                end = next;
            }
        }
        start[0] = end[-1] = size;
        start[1] = end[-2] = BLOCK_FREE;
    }
}
