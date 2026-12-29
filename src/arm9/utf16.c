#include "utf16.h"

unsigned Utf16StrLen(const u16 *text)
{
    unsigned len = (unsigned)-1;

    do {
        len++;
    } while (*text++);
    return len;
}

u16 *Utf16StrCpy(u16 *dst, const u16 *src)
{
    u16 *p = dst;

    while ((*p++ = *src++) != 0) {
    }
    return dst;
}

u16 *Utf16StrNCpy(u16 *dst, const u16 *src, unsigned count)
{
    u16 *p = dst;

    while (count) {
        if ((*p++ = *src++) == 0) {
            while (--count)
                *p++ = 0;
            break;
        }
        count--;
    }
    return dst;
}

u16 *Utf16StrCat(u16 *dst, const u16 *src)
{
    u16 *p = dst;

    while (*p++) {
    }
    p--;
    while ((*p++ = *src++) != 0) {
    }
    return dst;
}

int Utf16StrNCmp(const u16 *left, const u16 *right, unsigned count)
{
    while (count) {
        u16 b = *right++;
        u16 a = *left++;

        if (a != b)
            return a - b;
        if (!a)
            break;
        count--;
    }
    return 0;
}

u16 *Utf16StrChr(const u16 *text, u16 ch)
{
    const u16 *next = text + 1;
    u16 c = *text;

    while (c) {
        if (c == ch)
            return (u16 *)(next - 1);
        c = *next++;
    }
    return ch ? 0 : (u16 *)(next - 1);
}
