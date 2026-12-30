#include "boot.h"

__attribute__((noreturn)) void recover7(void);

void stage(void)
{
    publish(READY);
    waitFor(MAPPED);
    if ((*(volatile uint16_t *)0x04000130 & 12) == 0)
        recover7();

    // The BIOS firmware reader takes a byte offset and a byte count.
    // BIOS 固件读取例程使用字节偏移和字节长度，按键分支在读取二级固件之前。
    void (*readFlash)(unsigned, void *, unsigned) = (void *)0x2437;
    readFlash(SECONDARY, BUFFER, PACKED_BYTES);
    publish(LOADED);
    waitFor(VERIFIED);
    for (unsigned i = 0; i < P2_BYTES; i += 4)
        *(uint32_t *)(P2 + i) = *(const uint32_t *)(EXPANDED + P1_BYTES + i);
    publish(INSTALLED);
    waitFor(0);
    publish(0);
    ((void (*)(void))P2)();
}
