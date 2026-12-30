#include "boot.h"
#ifndef RAW_SECONDARY
#ifdef DYNAMIC_BOOT
#include "../inflate.h"
#else
#include "inflate.h"
#endif
#endif

__attribute__((noreturn)) void recover9(void);

static unsigned crc16(const void *p, unsigned bytes)
{
    register unsigned r0 __asm__("r0") = 0xffff;
    register const void *r1 __asm__("r1") = p;
    register unsigned r2 __asm__("r2") = bytes;
    __asm__ volatile("swi 0x0e" : "+r"(r0), "+r"(r1), "+r"(r2) : : "r3", "memory", "cc");
    return r0;
}

void stage(void)
{
    waitFor(READY);
    *(volatile uint8_t *)0x04000247 = 3;
    publish(MAPPED);
    unsigned mode;
    do {
        mode = SYNC & 15;
    } while (mode != RECOVER && mode != LOADED);
    if (mode == RECOVER)
        recover9();

#ifndef RAW_SECONDARY
    if (crc16(BUFFER, PACKED_BYTES) != PACKED_CRC ||
        !expandBoot(BUFFER, STREAM_BYTES, EXPANDED, P1_BYTES + P2_BYTES))
        for (;;) {}
#endif
    // For raw storage the input and the linked image are the same bytes.
    // 原始模式下读入的就是 P1、P2，联合 CRC 通过前不允许任一核交接。
    if (crc16(EXPANDED, P1_BYTES + P2_BYTES) != ORIGINAL_CRC)
        for (;;) {}

    for (unsigned i = 0; i < P1_BYTES; i += 4)
        *(uint32_t *)(P1 + i) = *(const uint32_t *)(EXPANDED + i);

    // Restore the entry pair published by the BIOS for the retail image.
    // 恢复原版双核入口，保留其余卡带和 BIOS 状态。
    volatile uint32_t *entries = (volatile uint32_t *)0x027ff820;
    entries[0] = (uint32_t)P1;
    entries[1] = (uint32_t)P2;
    publish(VERIFIED);
    waitFor(INSTALLED);
    publish(0);
    ((void (*)(void))P1)();
}
