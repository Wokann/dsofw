#ifndef COMPACT_LAYOUT_H
#define COMPACT_LAYOUT_H

/* The extend CRT clears Arm9WorkStart inside the retail 0x02300000 buffer.
 * Use the linked P3 destination until ARM7 copies both streams to staging.
 * P3 尚未执行时暂存两条流，避开无线工作区、ARM9 清零区和已经还原的 P5。 */
#define COMPACT_STREAMS 0x02362000u
#define COMPACT_P5      0x0237e000u
#define COMPACT_CAPACITY (COMPACT_P5 - COMPACT_STREAMS)

#endif
