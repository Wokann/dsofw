#include "utf16.h"

u16 *WriteTwoDigits(u16 *dst, int value)
{
    dst[0] = DecimalDigits[value / 10 % 10];
    dst[1] = DecimalDigits[value % 10];
    dst[2] = 0;
    return dst + 2;
}

u16 *WriteDecimal(u16 *dst, int value)
{
    if (value < 10) {
        dst[0] = DecimalDigits[value];
        dst[1] = 0;
        return dst + 1;
    }
    return WriteTwoDigits(dst, value);
}
