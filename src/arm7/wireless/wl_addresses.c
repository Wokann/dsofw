#include "radio_service.h"

static inline void WriteAddress(u16 *dst, const u16 *src)
{
    dst[0] = src[0];
    dst[1] = src[1];
    dst[2] = src[2];
}

void CopyWlAddress(u16 *dst, const u16 *src)
{
    WriteAddress(dst, src);
}

void CopyWlAddressPair(u16 *dst, const u16 *first, const u16 *second)
{
    WriteAddress(dst, first);
    WriteAddress(dst + 3, second);
}

void CopyWlAddressTriple(u16 *dst, const u16 *first, const u16 *second, const u16 *third)
{
    WriteAddress(dst, first);
    WriteAddress(dst + 3, second);
    WriteAddress(dst + 6, third);
}
