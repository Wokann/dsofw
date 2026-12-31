#ifndef COMPACT_LAYOUT_H
#define COMPACT_LAYOUT_H

/* The extend CRT clears Arm9WorkStart inside the retail 0x02300000 buffer.
 * Use the linked P3 destination until ARM7 copies both streams to staging.
 * P3 尚未执行时暂存两条流，避开无线工作区、ARM9 清零区和已经还原的 P5。 */
#define COMPACT_STREAMS 0x02362000u
#define COMPACT_P5      0x0237e000u
#define COMPACT_CAPACITY (COMPACT_P5 - COMPACT_STREAMS)

// The flat P5 dictionary omits the two 11x12 planes. Its SDAT stays
// pristine while the sound engine edits the live copy.
// 去掉两套 11×12 点阵的 P5 字典保留原始 SDAT，声音引擎只改运行副本。
#define COMPACT_FONT_ENTRY 0x023F6024u
#define COMPACT_CRC_ENTRY  0x023F6028u
#define COMPACT_FLAT ((unsigned char *)0x02170000)
#define COMPACT_PLANES (18u * (2930 + 7226))
#define COMPACT_TAIL 0x023e968cu
// Linked order is panels, maps and palettes, keyboard and menu, logos.
// Only the archive moves maps and logos ahead of the unused graphics.
// 链接地址保持面板、地图和调色板、键盘和菜单、徽标的顺序。仅在压缩流里提前地图和徽标。
#define COMPACT_PANELS 0x023c03f4u
#define COMPACT_MAPS   0x023c6f74u
#define COMPACT_KEYS   0x023cd174u
#define COMPACT_LOGOS  0x023e3ca8u
#define COMPACT_PANEL_BYTES (COMPACT_MAPS - COMPACT_PANELS)
#define COMPACT_MAP_BYTES (COMPACT_KEYS - COMPACT_MAPS)
#define COMPACT_LOGO_BYTES (COMPACT_TAIL - COMPACT_LOGOS)
#define COMPACT_PREFIX (COMPACT_PANELS - COMPACT_P5 - COMPACT_PLANES)
#define COMPACT_EARLY (COMPACT_PREFIX + COMPACT_MAP_BYTES + COMPACT_LOGO_BYTES)
#define COMPACT_MESSAGES (COMPACT_TAIL - COMPACT_P5 - COMPACT_PLANES)
#define COMPACT_MENU_TILES 67840u
#define COMPACT_SNAPSHOT (COMPACT_FLAT + (0x023bbe64u - COMPACT_P5 - COMPACT_PLANES))
// The uncached word is outside the glyph counters. Once ARM7 has copied
// the helper back to WRAM, the stream token buffer can reclaim its copy.
// 状态字位于字库计数区外的非缓存页。ARM7 把代码搬回 WRAM 后，符号缓冲区可覆盖副本。
#define COMPACT_WORK (*(volatile unsigned long *)0x0207fffc)
#define COMPACT_HELPER ((void *)0x02260000)
// Preserve the BIOS-loaded ARM9 prefix above the stream tokens until P5 is done.
// 在压缩流工作区上方暂存 BIOS 预读的卡带首段，P5 完成后归还。
#define COMPACT_CARD_SAVE ((void *)0x0227c000)
#define COMPACT_CARD_BYTES 0x4000u
#define COMPACT_CARD_RANGE(addr) ((addr) - 0x02000000u <= 0x278000u && !((addr) & 3))
#define COMPACT_WRAM 0x0380e000u
#define COMPACT_HELPER_BYTES 0x1000u
#define COMPACT_STREAM_ENTRY (COMPACT_WRAM + 0x25u)
enum { COMPACT_IDLE, COMPACT_PROGRAM_READY, COMPACT_STREAMS_READY };

#endif
