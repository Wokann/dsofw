#pragma once
#define SYNC (*(volatile u16 *)0x04000180)
#define ARCHIVE ((Header *)0x021c0000)
#define EXPANDED ((u8 *)0x02120000)
#include "codec.h"
#define SCRATCH ((void *)0x01ff9000)
#define BOOT_PAIR ((u8 *)0x02200000)
#define SIGNED_STREAMS ((u8 *)COMPACT_STREAMS)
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
