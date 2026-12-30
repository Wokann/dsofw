#include "boot.h"
#include "streams.h"

_Static_assert(sizeof(Header) == 88 && (PREFIX_BYTES & 31) == 0 &&
               PREFIX_BYTES > sizeof(Header) + 64 && PREFIX_BYTES < MAX_PACKED - 2,
               "invalid SPI prefix");

// Keep the match window and Huffman tables in P2's WRAM until both
// streams are complete. Only the sequential token buffer uses main RAM.
// 匹配窗口和哈夫曼表暂用 P2 目标区，重建完成后再写入 P2。符号数组顺序读写主存。
#define STREAM_BUFFER ((StreamBuffer *)0x02240000)
_Static_assert(sizeof(StreamWork) <= 0x0380e000 - (u32)ORIGINAL7, "stream tables overlap ARM7 bootstrap");
_Static_assert((u32)EXPANDED + (COMPACT_STREAMS - (u32)ORIGINAL9) + 0x13800 +
               COMPACT_CAPACITY + 0x14000 + (0x023f8000 - COMPACT_P5) <= (u32)STREAM_BUFFER &&
               (u32)STREAM_BUFFER + sizeof(StreamBuffer) <= 0x02280000, "stream buffer overlaps firmware");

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
    readArchive();
    SYNC = 0xa00;
    waitFor(8);  // ARM9 has finished P1-P4. / ARM9 已还原 P1-P4。
    // ARM9 owns P5. P3 and P4 remain read-only until both CPUs finish.
    // ARM9 独立处理 P5。双核交接前 P3、P4 原始内容保持只读。
    const Header *h = ARCHIVE;
    const u8 *p3 = EXPANDED + h->size[0] + h->size[1];
    StreamWork *w = (StreamWork *)ORIGINAL7;
    for (u32 i = 0; i < COMPACT_CAPACITY; i += 4)
        *(u32 *)(SIGNED_STREAMS + i) = 0;
    u32 next = restoreStream(w, STREAM_BUFFER, SIGNED_STREAMS, 0, p3, h->size[2]);
    if (!next || !restoreStream(w, STREAM_BUFFER, SIGNED_STREAMS, next, p3 + h->size[2], h->size[3]))
        stop();
    copyWords(ORIGINAL7, EXPANDED + h->size[0], h->size[1]);
    SYNC = 0x900;
    waitFor(0);
    SYNC = 0;
    ((void (*)(void))ORIGINAL7)();
    stop();
}
