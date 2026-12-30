#define COMPACT_ARM9
#include "boot.h"

_Static_assert(sizeof(Workspace) <= 0xb0000, "scratch overlaps stack");

_Static_assert(sizeof(Workspace) % 4 == 0 && sizeof(Mixer) % 4 == 0,
               "decoder workspace must clear in whole words");

// The first 16 KiB of scratch is mapped to DTCM by EnableDecoderCache.
// 解码工作区前 16 KiB 映射至 DTCM，容纳高频访问的模型和查表数据。
_Static_assert((u32)SCRATCH == 0x02040000 && MAX_PACKED <= (u32)SCRATCH - (u32)ARCHIVE,
               "DTCM mapping must start at scratch and follow the archive");
_Static_assert(__builtin_offsetof(Workspace, lz.mix.literals) <= 0x4000 &&
               __builtin_offsetof(Workspace, work.reverse) <= 0x4000,
               "hot decoder tables exceed DTCM");

// Region 7 caches the 4 KiB following DTCM. Keep both frequently used
// tables within the combined window as the decoder evolves.
// 区域 7 缓存 DTCM 后的 4 KiB，确保两种解码器的常用表均在此范围内。
_Static_assert(__builtin_offsetof(Workspace, lz.mix.previous) <= 0x5000 &&
               __builtin_offsetof(Workspace, work.middle) <= 0x5000,
               "frequent counters exceed DTCM and cached page");

void EnableDecoderCache(void);

#ifdef EXTEND_FAILSAFE
__attribute__((noreturn)) void recover9(void);
#endif

void stage(void)
{
    Header *h = ARCHIVE;
    waitFor(5);
    *(volatile u8 *)0x04000247 = 3;
    SYNC = 0x600;
    // ARM7 may have proceeded from 7 (prefix) to 10 (entire archive).
    // ARM7 可能已从首段完成的 7 跳到整包完成的 10。
    while ((SYNC & 15) < 7) {
    }
#ifdef EXTEND_FAILSAFE
    if ((SYNC & 15) == 12)
        recover9();
#endif
    EnableDecoderCache();
    if (expand(h, EXPANDED, SCRATCH))
        stop();
    u8 *p5 = EXPANDED + h->size[0] + h->size[1] + h->size[2] + h->size[3];
    copyBackward(ORIGINAL9, EXPANDED, h->size[0]);
    copyBackward((u8 *)h->resourceAddress, p5, h->size[4]);
    // Finish P1/P5 stores before executing P1 and restore the prior buffer map.
    // 先完成 P1 和 P5 的全部写入，恢复写缓冲设置后再进入 P1。
    __asm__ volatile("mcr p15, 0, %0, c7, c10, 4\n"
                     "mcr p15, 0, %1, c3, c0, 0" : : "r"(0), "r"(0xc8) : "memory");
    waitFor(9);  // ARM7 has rebuilt both streams and installed P2. / ARM7 已重建两条流并还原 P2。
    SYNC = 0;
    ((void (*)(void))ORIGINAL9)();
    stop();
}
