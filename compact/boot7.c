#include "boot.h"
#include "streams.h"

_Static_assert(sizeof(Header) == 88 && (PREFIX_BYTES & 31) == 0 &&
               PREFIX_BYTES > sizeof(Header) + 64 && PREFIX_BYTES < MAX_PACKED - 2,
               "invalid SPI prefix");

// P1 and P2 now run at their linked addresses. Reuse the former boot-pair
// copy for stream matching and trees, leaving ARM7 WRAM to the system services.
// 两核已经在链接地址运行。用启动程序副本所在的主存建匹配窗口和树，不再占用 P2。
#define STREAM_BUFFER ((StreamBuffer *)0x02240000)
_Static_assert(COMPACT_WRAM == 0x0380e000 && COMPACT_HELPER_BYTES == 4096 &&
               (u32)COMPACT_HELPER + COMPACT_HELPER_BYTES <= 0x02280000, "check helper relocation");
_Static_assert((u32)BOOT_PAIR + sizeof(StreamWork) <= (u32)STREAM_BUFFER, "stream tables overlap tokens");
_Static_assert((u32)EXPANDED + (COMPACT_STREAMS - (u32)ORIGINAL9) + 0x13800 +
               COMPACT_CAPACITY + 0x14000 <= (u32)ARCHIVE &&
               (u32)ARCHIVE + MAX_PACKED <= (u32)BOOT_PAIR &&
               (u32)BOOT_PAIR + (COMPACT_STREAMS - (u32)ORIGINAL9) + 0x13800 <= (u32)COMPACT_HELPER &&
               (u32)STREAM_BUFFER + sizeof(StreamBuffer) <= (u32)COMPACT_CARD_SAVE &&
               (u32)COMPACT_CARD_SAVE + COMPACT_CARD_BYTES <= 0x02280000, "card save overlaps decoder");

#define CONTROL (*(volatile u16 *)0x040001c0)
#define DATA (*(volatile u16 *)0x040001c2)
static u8 transfer(u8 value)
{
    DATA = value;
    while (CONTROL & 0x80) {
    }
    return DATA;
}

// One transfer is in flight on entry and on return.
// 进入和退出时各有一个字节正在传输。
static __attribute__((noinline)) void readBlock(volatile u8 *dst, volatile u8 *end)
{
    do {
        while (CONTROL & 0x80) {
        }
        u8 value = DATA;
        DATA = 0;
        *dst++ = value;
    } while (dst != end);
}

static void readArchive(void)
{
    volatile u8 *dst = (volatile u8 *)ARCHIVE;
    while (CONTROL & 0x80) {
    }
    CONTROL = 0x8900;
    transfer(3);
    transfer(PAYLOAD >> 16);
    transfer((PAYLOAD >> 8) & 255);
    transfer(PAYLOAD & 255);
    // Start the next byte before storing the previous one in main RAM.
    // Keep chip select asserted until the final byte, as in transfer().
    // 先启动下一字节，再写回前一字节。最后一字节才释放片选。
    DATA = 0;
    readBlock(dst, dst + PREFIX_BYTES);
    SYNC = 0x700;
    readBlock(dst + PREFIX_BYTES, dst + MAX_PACKED - 2);
    while (CONTROL & 0x80) {
    }
    u8 value = DATA;
    CONTROL = 0x8100;
    DATA = 0;
    dst[MAX_PACKED - 2] = value;
    while (CONTROL & 0x80) {
    }
    dst[MAX_PACKED - 1] = DATA;
    CONTROL = 0;
}

#ifdef EXTEND_FAILSAFE
__attribute__((noreturn)) void recover7(void);
#endif

// Before copying P2, use its WRAM to record the most recent glyph
// in each group. Rows 0..6 end 13 bits into the fifth halfword.
// 写入 P2 前，暂用其目标区存每组最近的字形。前七行占用第五个半字的低 13 位。
_Static_assert(HANGUL_KEYS * sizeof(const u16 *) <= COMPACT_WRAM - (u32)ORIGINAL7, "glyph table exceeds P2 scratch");
// Only the first seven rows are decoded for a lower-row reference.
// Save its halfword distance in the last word until ARM9 writes those rows.
// 复用下部的字形只解前七行，最后一个半字暂存回溯距离，留给 ARM9 还原后五行。
_Static_assert((HANGUL_END - HANGUL_FIRST) * 9 < 65536, "Hangul distance overflow");
static int prepareFonts(const Header *h)
{
    u8 *dst = (u8 *)COMPACT_P5;
    const Font *ko = h->fonts;
    const u16 **seen = (const u16 **)ORIGINAL7;
    for (int i = 0; i < HANGUL_KEYS; ++i)
        seen[i] = 0;
    const u16 *map = (const u16 *)(dst + ko->mapList) + 2;
    const u8 *tags = (const u8 *)h + h->bytes - ko[1].bytes - HANGUL_TAGS;
    u16 *p = (u16 *)(dst + ko->pixels) + 9 * HANGUL_FIRST;
    for (unsigned i = 0; i < HANGUL_END - HANGUL_FIRST; ++i, p += 9) {
        unsigned syllable = map[i + HANGUL_FIRST - KOREAN_MAP_FIRST] - 0xac00;
        if (syllable >= 11172)
            return 1;
        unsigned key = hangulKey(syllable);
        if (tags[i / 4] & (2u << ((i & 3) * 2))) {
            const u16 *lower = seen[key];
            if (!lower)
                return 1;
            p[8] = p - lower;
        }
        seen[key] = p;
    }
    return restoreSmall(h, dst);
}

__attribute__((section(".late")))
void finishStreams(void)
{
    const Header *h = ARCHIVE;
    u32 prefix = h->size[0] + h->size[1];
    StreamWork *w = (StreamWork *)BOOT_PAIR;
    restoreCalls(EXPANDED, prefix, prefix + h->size[2] + h->size[3]);
    for (u32 i = 0; i < COMPACT_CAPACITY; i += 4)
        *(u32 *)(SIGNED_STREAMS + i) = 0;
    u32 next = restoreStream(w, STREAM_BUFFER, SIGNED_STREAMS, 0, EXPANDED + prefix, h->size[2]);
    if (!next || !restoreStream(w, STREAM_BUFFER, SIGNED_STREAMS, next, EXPANDED + prefix + h->size[2], h->size[3]))
        stop();
}

void stage(void)
{
    SYNC = 0x500;
    waitFor(6);
#ifdef EXTEND_FAILSAFE
    // Only the cold Start+Select chord enters recovery. Do not probe Slot-2 on ordinary boots.
    // 仅在冷启动按住 Start+Select 时进入救砖，正常开机不探测 Slot-2。
    if (!(*(volatile u16 *)0x04000130 & 12))
        recover7();
#endif
    // Save before the first SPI block releases ARM9 to use the low RAM decoder.
    // 首批数据到齐后 ARM9 即可复用低地址主存，必须在这之前保存。
    u32 start = *(const u32 *)0x027ffe28;
    if (COMPACT_CARD_RANGE(start))
        copyWords(COMPACT_CARD_SAVE, (const u8 *)start, COMPACT_CARD_BYTES);
    readArchive();
    // Check the full archive while ARM9 decodes the independently checked prefix.
    // ARM9 解码已单独校验的首段时，ARM7 校验整包。
    const Header *h = ARCHIVE;
    if (h->bytes < PREFIX_BYTES || h->bytes > MAX_PACKED ||
        checksum((const u8 *)h + 12, h->bytes - 12) != h->crc) {
        SYNC = 0xb00;
        stop();
    }
    __asm__ volatile("" ::: "memory");
    SYNC = 0xa00;
    while ((SYNC & 15) < 13) {
    }
    __asm__ volatile("" ::: "memory");
    u32 prefix = h->size[0] + h->size[1];
    copyWords(BOOT_PAIR, EXPANDED, prefix);
    restoreCalls(BOOT_PAIR, 0, prefix);
    waitFor(14);
    __asm__ volatile("" ::: "memory");
    if (prepareFonts(h))
        stop();
    copyWords(ORIGINAL7, BOOT_PAIR + h->size[0], h->size[1]);
    // The ARM7 CRT clears the WRAM tail before the sound and UI services start.
    // ARM7 的 CRT 会清空 WRAM 尾部，等启动服务就绪后再从副本恢复重建函数。
    copyWords(COMPACT_HELPER, (const u8 *)COMPACT_WRAM, COMPACT_HELPER_BYTES);
    COMPACT_WORK = COMPACT_IDLE;
    __asm__ volatile("" ::: "memory");
    SYNC = 0x900;
    waitFor(0);
    SYNC = 0;
    ((void (*)(void))ORIGINAL7)();
    stop();
}
