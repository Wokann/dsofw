#include "boot.h"

void stage(void)
{
    publish(READY);
    waitFor(MAPPED);

    // The BIOS firmware reader takes a byte offset and a byte count.
    // BIOS 固件读取例程使用字节偏移和字节长度，输入区与输出区互不重叠。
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
