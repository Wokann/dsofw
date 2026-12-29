#include "bignum.h"

int BN_lshift(BIGNUM *r, const BIGNUM *a, int n)
{
    int words = n / BN_BITS2;
    int bits, carry, i;
    const u32 *src;
    u32 *dst;

    if (!bn_wexpand(r, a->top + words + 1))
        return 0;
    r->neg = a->neg;
    bits = n % BN_BITS2;
    carry = BN_BITS2 - bits;
    src = a->d;
    dst = r->d;
    dst[a->top + words] = 0;
    /* Work downwards so r can alias a. / 从高位向低位写入，支持原地左移。 */
    if (bits == 0) {
        for (i = a->top - 1; i >= 0; i--)
            dst[words + i] = src[i];
    } else {
        for (i = a->top - 1; i >= 0; i--) {
            u32 digit = src[i];

            dst[words + i + 1] |= digit >> carry;
            dst[words + i] = digit << bits;
        }
    }
    FillSignatureBytes(dst, 0, words * sizeof(u32));
    r->top = a->top + words + 1;
    bn_fix_top(r);
    return 1;
}

int BN_rshift(BIGNUM *r, const BIGNUM *a, int n)
{
    int words = n / BN_BITS2;
    int bits = n % BN_BITS2;
    int carry = BN_BITS2 - bits;
    int count;
    u32 *dst;
    const u32 *src;
    int i;

    if (words > a->top) {
        BN_set_word(r, 0);
        return 1;
    }
    if (r != a) {
        if (!bn_wexpand(r, a->top - words + 2))
            return 0;
        r->neg = a->neg;
    }
    src = a->d + words;
    dst = r->d;
    count = a->top - words;
    r->top = count;

    /* Whole-word shifts also copy the extra high word. / 整字右移时连同最高位后的一个字一起复制。 */
    if (bits == 0) {
        for (i = count + 1; i > 0; i--)
            *dst++ = *src++;
    } else {
        u32 digit = *src++;

        for (i = 1; i < count; i++) {
            u32 low = digit >> bits;

            digit = *src++;
            *dst++ = low | (digit << carry);
        }
        *dst = digit >> bits;
        dst[1] = 0;
    }
    bn_fix_top(r);
    return 1;
}
