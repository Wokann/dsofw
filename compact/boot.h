#pragma once
#include "codec.h"
// IPCSYNC values between archive transfer (7) and program handoff (8).
// 读取完成 (7) 和交接 (8) 之间的双核同步信号。
enum { PREFIX_CHECKED = 10, ARCHIVE_CHECKED = 11, FONT_READY = 12 };
#define SYNC (*(volatile u16 *)0x04000180)
#define ARCHIVE ((Header *)0x02000000)
#define SCRATCH ((void *)0x02040000)
#define EXPANDED ((u8 *)0x02120000)
#define SIGNED_STREAMS ((u8 *)0x02300000)
#define ORIGINAL9 ((u8 *)0x02320000)
#define ORIGINAL7 ((u8 *)0x037fa800)
static inline void waitFor(int step)
{
    while ((SYNC & 15) != step) {
    }
}
static inline void copyWords(u8 *dst, const u8 *src, u32 bytes)
{
    for (u32 i = 0; i < bytes; i += 4)
        *(u32 *)(dst + i) = *(const u32 *)(src + i);
}
static inline void stop(void)
{
    for (;;) {
    }
}
