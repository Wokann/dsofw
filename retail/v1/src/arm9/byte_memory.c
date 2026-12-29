#include "types.h"
#include "byte_memory.h"

static void MemSetCore(void *dst, int value, u32 size)
{
    u8 *bytes = dst;
    u32 pattern = (u8)value;

    if (size >= 32) {
        u32 *words;
        u32 n = -(u32)bytes & 3;

        if (n) {
            size -= n;
            do {
                *bytes++ = (u8)pattern;
            } while (--n);
        }
        if (pattern)
            pattern |= (pattern << 24) | (pattern << 16) | (pattern << 8);

        /* Write aligned 32-byte blocks, then words and trailing bytes.
         * 按字对齐后，每轮填充 32 字节，余量先按字再按字节处理。 */
        words = (u32 *)bytes;
        for (n = size >> 5; n; n--) {
            *words++ = pattern;
            *words++ = pattern;
            *words++ = pattern;
            *words++ = pattern;
            *words++ = pattern;
            *words++ = pattern;
            *words++ = pattern;
            *words++ = pattern;
        }
        for (n = (size & 31) >> 2; n; n--)
            *words++ = pattern;
        bytes = (u8 *)words;
        size &= 3;
    }
    while (size) {
        *bytes++ = (u8)pattern;
        size--;
    }
}

void *FillAndReturn(void *dst, int value, u32 size)
{
    MemSetCore(dst, value, size);
    return dst;
}

int CompareBytes(const void *lhs, const void *rhs, u32 size)
{
    const u8 *a = lhs, *b = rhs;

    while (size) {
        if (*a++ != *b++)
            return a[-1] < b[-1] ? -1 : 1;
        size--;
    }
    return 0;
}
