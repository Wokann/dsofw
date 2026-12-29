#include "nitro/mi.h"
#include "signature_heap.h"

void *FillSignatureBytes(void *dst, int value, u32 size)
{
    if (!dst)
        return 0;
    MI_CpuFill8(dst, (unsigned char)value, size);
    return dst;
}

void *CopySignatureBytes(void *dst, const void *src, u32 size)
{
    if (!dst || !src)
        return 0;
    MI_CpuCopy8(src, dst, size);
    return dst;
}
