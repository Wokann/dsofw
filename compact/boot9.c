#define COMPACT_ARM9
#include "boot.h"
#include "streams.h"
_Static_assert(sizeof(Model) <= 0xb0000 && sizeof(StreamWork) <= 0xb0000,
               "scratch overlaps stack");

_Static_assert((u32)SCRATCH == 0x02040000 && MAX_PACKED <= (u32)SCRATCH - (u32)ARCHIVE &&
               sizeof(Model) <= 0x4000 && __builtin_offsetof(StreamWork, last) == 0 &&
               sizeof(((StreamWork *)0)->last) == 0x4000, "DTCM layout");
void EnableDecoderCache(void);

void stage(void)
{
    Header *h = ARCHIVE;
    waitFor(5);
    *(volatile u8 *)0x04000247 = 3;
    SYNC = 0x600;
    waitFor(7);
    EnableDecoderCache();
    if (checkArchive(h))
        stop();
    // Let ARM7 restore the P5 bitmaps while ARM9 unpacks the remaining data.
    // ARM7 并行还原 P5 点阵，ARM9 处理其余数据。
    SYNC = ARCHIVE_CHECKED << 8;
    if (expandBody(h, EXPANDED, (u8 *)h->resourceAddress, SCRATCH))
        stop();
    u8 *p3 = EXPANDED + h->size[0] + h->size[1];
    u8 *p4 = p3 + h->size[2];
    copyBody(ORIGINAL9, EXPANDED, h->size[0]);
    // Keep both streams outside the cartridge load and clear ranges.
    // 卡带预装载和清零均在此暂存区下方结束。
    for (u32 i = 0; i < 0x20000; i += 4)
        *(u32 *)(SIGNED_STREAMS + i) = 0;
    u32 next = restoreStream(SCRATCH, SIGNED_STREAMS, 0, p3, h->size[2]);
    if (!next || !restoreStream(SCRATCH, SIGNED_STREAMS, next, p4, h->size[3]))
        stop();
    waitFor(FONT_READY);
    SYNC = 0x800;
    waitFor(9);
    SYNC = 0;
    ((void (*)(void))ORIGINAL9)();
    stop();
}
