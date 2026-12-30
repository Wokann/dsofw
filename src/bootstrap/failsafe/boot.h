#pragma once
#include <stdint.h>
#include "image.h"

#define SYNC (*(volatile uint16_t *)0x04000180)
#define EXPANDED ((uint8_t *)0x023c4000)
#ifdef RAW_SECONDARY
// ARM7 reads P1 and P2 directly into the normal handoff buffer.
// 原始二级程序直接读入双核交接区，CRC 通过前不覆盖运行地址。
#define BUFFER EXPANDED
_Static_assert(PACKED_BYTES == P1_BYTES + P2_BYTES, "incorrect raw boot size");
#elif defined(SHARED_SCRATCH)
#define BUFFER ((uint8_t *)(0x023fb000 - PACKED_BYTES))
#else
#define BUFFER ((uint8_t *)0x023e4000)
#endif
#define P1 ((uint8_t *)0x02320000)
#define P2 ((uint8_t *)0x037fa800)

// Keep temporary storage above the BIOS cartridge window (last possible
// destination 0x023bfe00, up to 0x4000 bytes) and below the ARM9 stack.
// 避开 BIOS 已读入的卡带首段及 ARM9 栈。校验完成前不写两个原版目标区。
_Static_assert(P1_BYTES && P2_BYTES && !((P1_BYTES | P2_BYTES | PACKED_BYTES) & 3),
               "unaligned images");
_Static_assert((uintptr_t)EXPANDED >= 0x023bfe00 + 0x4000 &&
               (uintptr_t)P1 + P1_BYTES <= (uintptr_t)EXPANDED &&
#ifdef SHARED_SCRATCH
               (uintptr_t)BUFFER >= (uintptr_t)EXPANDED &&
               (uintptr_t)EXPANDED + P1_BYTES + P2_BYTES <= 0x023fb000 &&
#else
               (uintptr_t)EXPANDED + P1_BYTES + P2_BYTES <= (uintptr_t)BUFFER &&
#endif
               (uintptr_t)BUFFER + PACKED_BYTES <= 0x023fb000, "image overlaps input or stack");
_Static_assert(P2_BYTES <= 0x0380e000 - 0x037fa800, "P2 overlaps ARM7 stage");

enum { READY = 5, MAPPED = 6, LOADED = 7, VERIFIED = 8, INSTALLED = 9, RECOVER = 12 };

static inline void waitFor(unsigned value)
{
    while ((SYNC & 15) != value) {
    }
}

static inline void publish(unsigned value)
{
    __asm__ volatile("" ::: "memory");
    SYNC = value << 8;
}
