#define COMPACT_ARM7
#include "boot.h"
_Static_assert(sizeof(GlyphModel) + 1024 <= 0x1000, "font model exceeds ARM7 stack budget");
#define CONTROL (*(volatile u16 *)0x040001c0)
#define DATA (*(volatile u16 *)0x040001c2)
static u8 transfer(u8 value)
{
    DATA = value;
    while (CONTROL & 0x80) {
    }
    return DATA;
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
    for (u32 i = 0; i < MAX_PACKED - 1; i++) {
        while (CONTROL & 0x80) {
        }
        u8 value = DATA;
        if (i == MAX_PACKED - 2)
            CONTROL = 0x8100;
        DATA = 0;
        dst[i] = value;
    }
    while (CONTROL & 0x80) {
    }
    dst[MAX_PACKED - 1] = DATA;
    CONTROL = 0;
}

void stage(void)
{
    SYNC = 0x500;
    waitFor(6);
    readArchive();
    SYNC = 0x700;
    waitFor(ARCHIVE_CHECKED);
    if (expandFont(ARCHIVE, (u8 *)ARCHIVE->resourceAddress))
        stop();
    SYNC = FONT_READY << 8;
    waitFor(8);
    // ARM9 has assigned both shared WRAM banks to ARM7. / ARM9 已将两块共享 WRAM 交给 ARM7。
    copyWords(ORIGINAL7, EXPANDED + ARCHIVE->size[0], ARCHIVE->size[1]);
    SYNC = 0x900;
    waitFor(0);
    SYNC = 0;
    ((void (*)(void))ORIGINAL7)();
    stop();
}
