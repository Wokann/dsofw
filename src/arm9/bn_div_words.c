#include "bignum.h"

u32 bn_div_words(u32 hi, u32 lo, u32 d)
{
    u32 dh, dl, q, ret = 0;
    u32 th, tl, tmp;
    int count = 2;
    int shift;

    if (!d)
        return ~0UL;
    shift = BN_num_bits_word(d);
    if (shift != 32 && hi > (1UL << shift))
        return 0;
    shift = 32 - shift;
    if (hi >= d)
        hi -= d;
    if (shift) {
        d <<= shift;
        hi = (hi << shift) | (lo >> (32 - shift));
        lo <<= shift;
    }

    /* Form the quotient one 16-bit half at a time.
     * 每轮求出商的一个 16 位半字。 */
    dh = (d >> 16) & 0xffff;
    dl = d & 0xffff;
    for (;;) {
        if ((hi >> 16) == dh)
            q = 0xffff;
        else
            q = hi / dh;
        th = q * dh;
        tl = q * dl;
        for (;;) {
            tmp = hi - th;
            if (tmp & 0xffff0000)
                break;
            if (tl <= ((tmp << 16) + ((lo >> 16) & 0xffff)))
                break;
            th -= dh;
            tl -= dl;
            q--;
        }

        th = q * dh;
        tl = q * dl;
        tmp = tl >> 16;
        tl = (tl & 0xffff) << 16;
        th += tmp;
        if (lo < tl)
            th++;
        lo -= tl;
        if (hi < th) {
            hi += d;
            q--;
        }
        hi -= th;
        if (!--count)
            break;
        ret = (q & 0xffff) << 16;
        hi = (hi << 16) | (lo >> 16);
        lo = (lo & 0xffff) << 16;
    }
    ret |= q;
    return ret;
}
