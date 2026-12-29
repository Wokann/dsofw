#include "boot_transfer.h"
#include "spi_service.h"

void AlignStagedStream(const void *volatile *cursor)
{
    const void *start = *cursor;
    u32 remainder = (u32)start & 7;
    if (remainder) {
        u32 padding = 8 - remainder;
        Arm7FillBytes((void *)start, 0, padding);
        *cursor = (const u8 *)*cursor + padding;
    }
}
