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
    /* Save the BIOS cartridge prefix before SPI and expansion reuse main RAM.
     * P1 ends by 0x02364000. The ARM9 decoder starts at 0x02368000.
     * BIOS 预读的首段可能落在解压工作区。借用 P1 与 ARM9 解码器之间的 16 KB。 */
    u32 start = *(const u32 *)0x027ffe28;
    u8 *saved = (u8 *)0x02364000;
    int preserve = start - 0x02000000u <= 0x2fc000u && !(start & 3) &&
                   *(const u32 *)0x027ffe20 < 0x8000;
    if (preserve)
        copyWords(saved, (const u8 *)start, 0x4000);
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
    if (preserve)
        copyWords((u8 *)start, saved, 0x4000);
    SYNC = 0x900;
    waitFor(0);
    SYNC = 0;
    ((void (*)(void))ORIGINAL7)();
    stop();
}
