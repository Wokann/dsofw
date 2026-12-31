#define COMPACT_ARM9
#include "boot.h"
#include "streams.h"
_Static_assert(sizeof(Model) <= 0xb0000 && sizeof(StreamWork) <= 0xb0000,
               "scratch overlaps stack");

_Static_assert((u32)SCRATCH == 0x02040000 && MAX_PACKED <= (u32)SCRATCH - (u32)ARCHIVE &&
               sizeof(Model) <= 0x4000 && __builtin_offsetof(StreamWork, last) == 0 &&
               sizeof(((StreamWork *)0)->last) == 0x4000, "DTCM layout");
__attribute__((noreturn)) void EnableDecoderCache(void);

// ARM7 can finish the font before the decoder reaches this boundary.
// ARM9 到达首段边界时，ARM7 可能已经还原好字库。
static void waitArchive(void)
{
    while ((SYNC & 15) < ARCHIVE_CHECKED) {
    }
    __asm__ volatile("" ::: "memory");
}

void stage(void)
{
    waitFor(5);
    *(volatile u8 *)0x04000247 = 3;
    SYNC = 0x600;
    waitFor(7);
    EnableDecoderCache();
}

void decodeBody(void)
{
    Header *h = ARCHIVE;
    if (checkArchive(h))
        stop();
    // ARM7 starts the bitmaps once both CRCs pass. / 两项校验通过后 ARM7 还原点阵。
    SYNC = PREFIX_CHECKED << 8;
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
    // Drain shared RAM before ARM7 copies P2 and restores the cartridge prefix.
    // ARM7 拷贝 P2 和恢复卡带预读区之前，排空主存写缓冲。
    __asm__ volatile("mcr p15, 0, %0, c7, c10, 4\n"
                     "mcr p15, 0, %1, c3, c0, 0" : : "r"(0), "r"(8) : "memory");
    SYNC = 0x800;
    waitFor(9);
    SYNC = 0;
    ((void (*)(void))ORIGINAL9)();
    stop();
}
