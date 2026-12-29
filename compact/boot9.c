#include "boot.h"
#include "streams.h"
_Static_assert(sizeof(Workspace) <= 0xb0000 && sizeof(StreamWork) <= 0xb0000,
               "scratch overlaps stack");

void EnableDecoderCache(void);

void stage(void)
{
    Header *h = ARCHIVE;
    waitFor(5);
    *(volatile u8 *)0x04000247 = 3;
    SYNC = 0x600;
    waitFor(7);
    EnableDecoderCache();
    if (expand(h, EXPANDED, SCRATCH))
        stop();
    u8 *p3 = EXPANDED + h->size[0] + h->size[1];
    u8 *p4 = p3 + h->size[2];
    copyWords(ORIGINAL9, EXPANDED, h->size[0]);
    copyWords((u8 *)h->resourceAddress, p4 + h->size[3], h->size[4]);
    // P3 is not executed until ARM7 has moved both streams to staging.
    // P3 目的区暂存两条流，ARM7 复制完成后才由界面解压覆盖。
    for (u32 i = 0; i < COMPACT_CAPACITY; i += 4)
        *(u32 *)(SIGNED_STREAMS + i) = 0;
    u32 next = restoreStream(SCRATCH, SIGNED_STREAMS, 0, p3, h->size[2]);
    if (!next || !restoreStream(SCRATCH, SIGNED_STREAMS, next, p4, h->size[3]))
        stop();
    SYNC = 0x800;
    waitFor(9);
    SYNC = 0;
    ((void (*)(void))ORIGINAL9)();
    stop();
}
