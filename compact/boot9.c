#define COMPACT_ARM9
#include "boot.h"

_Static_assert(sizeof(Workspace) % 4 == 0 && sizeof(Mixer) % 4 == 0,
               "decoder workspace must clear in whole words");

// Reserve 4 KiB below the model for the private boot stack. The main CRT
// later resets both TCM banks and selects the firmware stack.
// 模型前 4 KiB 留给引导栈。主程序 CRT 会重设 ITCM、DTCM 和栈。
_Static_assert((u32)SCRATCH == 0x01ff9000 && (u32)ARCHIVE == 0x021c0000 &&
               (u32)ARCHIVE + MAX_PACKED <= 0x02200000, "update decoder MPU regions");
_Static_assert((u32)SCRATCH + __builtin_offsetof(Workspace, lz.mix.previous) + 52 * 512 <= 0x02004000,
               "hot literal counters exceed TCM");
_Static_assert((u32)SCRATCH + LZ_SIZE <= (u32)&COMPACT_WORK, "cold model extends beyond scratch");
_Static_assert(__builtin_offsetof(Workspace, lz.mix) == sizeof(Model), "unexpected model padding");

_Static_assert((((u32)EXPANDED | COMPACT_P5) & 3) == 0 &&
               COMPACT_STREAMS + COMPACT_CAPACITY <= COMPACT_P5,
               "word-aligned LZ output must not overlap the staged streams");

__attribute__((noreturn)) void EnableDecoderCache(void);

#ifdef EXTEND_FAILSAFE
__attribute__((noreturn)) void recover9(void);
#endif

// P1 owns DTCM. Use free ITCM and the first 512 KiB for the late models until
// the P5 CRC check releases the staging area to the game loader.
// P1 已接管 DTCM。续解程序流和字库时，模型使用剩余 ITCM 和主存前 512 KiB。
#define LATE_WORK ((Work *)0x01ff9000)
_Static_assert((u32)LATE_WORK + __builtin_offsetof(Work, middle) <= 0x02000000, "hot tables exceed ITCM");
_Static_assert((u32)LATE_WORK + sizeof(Work) <= (u32)&COMPACT_WORK, "font scratch outside MPU window");
_Static_assert((u32)BOOT_PAIR + LZ_SIZE <= 0x02240000, "glyph save exceeds cache flush");
_Static_assert(COMPACT_PLANES == (WARNING_NATIVE + 7226) * 18, "update P5 dictionary layout");
_Static_assert((u32)(PAUSE + 2) <= (u32)SAVE_DATA, "checkpoint overlaps P5 model");
_Static_assert((u32)SAVE_DATA + LZ_SIZE <= 0x020f0000, "P5 model overlaps stack");
_Static_assert((u32)COMPACT_FLAT + 0x023f8000 - COMPACT_P5 - COMPACT_PLANES <= (u32)ARCHIVE,
               "resource dictionary overlaps archive");

static __attribute__((target("arm"), noinline)) void releaseImages(void)
{
    // Write back the dictionary and the temporary glyph save area before
    // ARM7 reuses both. No ARM9 reads from either buffer after this point.
    // 排空程序字典和临时字库副本的缓存。交接后 ARM9 不再读写这两块内存。
    for (u32 p = (u32)EXPANDED; p < 0x02240000; p += 32)
        __asm__ volatile("mcr p15, 0, %0, c7, c10, 1" : : "r"(p) : "memory");
    drainWrites();
    COMPACT_WORK = COMPACT_PROGRAM_READY;
}

// The boot pair is dead until ARM7 starts rebuilding streams. Save just the
// prefix shared with the LZ model and restore it before releasing that buffer.
// 双核已进入 P1、P2，借用启动副本保存与 LZ 模型重叠的字库工作区，交回 ARM7 前恢复。
static __attribute__((target("thumb"))) void resumeImages(void (*draw)(unsigned))
{
    Workspace *w = (Workspace *)LATE_WORK;
    const Header *h = ARCHIVE;
    copyBackward(BOOT_PAIR, (u8 *)w, LZ_SIZE);
    copyBackward((u8 *)w, (u8 *)SAVE_LZ, LZ_SIZE);
    if (unpack(EXPANDED, h->size[0] + h->size[1] + h->size[2] + h->size[3],
               0, &w->lz.model, &w->lz.mix, 1, draw))
        stop();
    copyBackward((u8 *)w, BOOT_PAIR, LZ_SIZE);
    releaseImages();
}

static __attribute__((target("thumb"), noinline)) void decodeFonts(const Header *h, void (*draw)(unsigned))
{
    Workspace *w = (Workspace *)LATE_WORK;
    u8 *stream = (u8 *)(h + 1) + h->codeBytes + h->dataBytes;
    unsigned base = 0;
    for (const Font *f = h->fonts; f != h->fonts + 2; ++f) {
        clearDecoder(LATE_WORK, sizeof(Work));
        if (fontcodec((u8 *)COMPACT_P5 + f->pixels, stream, LATE_WORK, 0, f->glyphs,
                      (u8 *)COMPACT_P5 + h->fonts->pixels, base,
                      f->bytes, draw) != f->bytes)
            stop();
        stream += f->bytes;
        base = f->glyphs;
    }
    // Resume the menu graphics and message banks. / 续解菜单图块和消息。
    u32 bytes = h->size[4] - COMPACT_PLANES;
    copyBackward((u8 *)w, (u8 *)SAVE_DATA, LZ_SIZE);
    if (unpack(COMPACT_FLAT, bytes, 0, &w->lz.model, &w->lz.mix, 0, draw))
        stop();
    // Banks are contiguous. Bound each table by its own BMG file before
    // undoing the delta encoding. The final CRC covers all eight banks.
    // 八份 BMG 连续存放。按各自文件长度限定偏移表，恢复后统一校验。
    u8 *file = COMPACT_FLAT + COMPACT_MESSAGES;
    u32 left = bytes - COMPACT_MESSAGES;
    for (int i = 0; i < 8; ++i) {
        if (left < 48)
            stop();
        u32 size = *(u32 *)(file + 8), count = *(u16 *)(file + 40);
        if (size > left || (size & 3) || size < 48 + 4 * count)
            stop();
        u32 *p = (u32 *)(file + 48);
        for (u32 j = 1; j < count; j++)
            p[j] += p[j - 1];
        file += size;
        left -= size;
    }
    // The dictionary is now dead. Restore the two holes, then put the
    // graphics in link order in the snapshot without touching live SDAT.
    // 字典已用完。填回两段延后图块，按链接顺序还原校验副本，避开运行中的声音数据。
    copyBackward((u8 *)COMPACT_PANELS, COMPACT_FLAT + COMPACT_EARLY, COMPACT_PANEL_BYTES);
    copyBackward((u8 *)COMPACT_KEYS, COMPACT_FLAT + COMPACT_EARLY + COMPACT_PANEL_BYTES,
                 COMPACT_LOGOS - COMPACT_KEYS);
    copyBackward(COMPACT_FLAT + COMPACT_PREFIX, (const u8 *)COMPACT_PANELS, COMPACT_TAIL - COMPACT_PANELS);
    // The decoder is finished. Use the first 4 KiB of its ITCM workspace
    // for four CRC16 tables. A byte at offset zero has three more bytes to go.
    // 解码结束，复用 ITCM 工作区前 4 KiB。字内第一个字节还需推进其余三个字节。
    u32 (*table)[256] = (u32 (*)[256])LATE_WORK;
    for (u32 i = 0; i < 256; ++i) {
        u32 crc = i;
        for (int j = 3; j >= 0; --j) {
            for (int bit = 0; bit < 8; ++bit)
                crc = (crc >> 1) ^ ((crc & 1) ? 0xa001 : 0);
            table[j][i] = crc;
        }
    }
    while (COMPACT_WORK != COMPACT_STREAMS_READY)
        if (draw)
            draw(0);
}

void finishCjk(void (*draw)(unsigned))
{
    const Header *h = ARCHIVE;
    u32 access;
    __asm__ volatile("mrc p15, 0, %0, c5, c0, 2" : "=r"(access));
    __asm__ volatile("mcr p15, 0, %0, c5, c0, 2\n"
                     "mcr p15, 0, %1, c6, c2, 0"
                     : : "r"(access | 0x100), "r"(0x02000025) : "memory");
    decodeFonts(h, draw);
    __asm__ volatile("mcr p15, 0, %0, c6, c2, 0\n"
                     "mcr p15, 0, %1, c5, c0, 2"
                     : : "r"(0), "r"(access) : "memory");
}

void stage(void)
{
    waitFor(5);
    *(volatile u8 *)0x04000247 = 3;
    SYNC = 0x600;
    // ARM7 may already have published the full CRC result (10 or 11).
    // ARM7 可能已从首段完成的 7 跳到整包校验结果 10 或 11。
    while ((SYNC & 15) < 7) {
    }
#ifdef EXTEND_FAILSAFE
    if ((SYNC & 15) == 12)
        recover9();
#endif
    EnableDecoderCache();
}

// Entered with a fresh stack from EnableDecoderCache. / 在新栈上进入，不再返回。
__attribute__((noreturn)) void decodeEarly(void)
{
    Header *h = ARCHIVE;
    if (expand(h, EXPANDED, SCRATCH))
        stop();
    // ARM7 fixes calls in its private copy and leaves the live dictionary alone.
    // ARM7 在副本里修复跳转，原字典保留到 P3/P4 续解完毕。
    waitFor(9);
    __asm__ volatile("" ::: "memory");
    copyBackward(ORIGINAL9, BOOT_PAIR, h->size[0]);
    // Flush the copies before executing P1. P1 restores the main font bitmaps.
    // 进入 P1 前排空写缓冲，主字库点阵交给 P1 还原。
    __asm__ volatile("mcr p15, 0, %0, c7, c10, 4\n"
                     "mcr p15, 0, %1, c3, c0, 0" : : "r"(0), "r"(0x08) : "memory");
    SYNC = 0;
    ((void (*)(void))ORIGINAL9)();
    for (;;) {}
}
