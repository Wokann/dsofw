#include "bignum.h"

int BN_add(BIGNUM *r, const BIGNUM *a, const BIGNUM *b)
{
    if (a->neg ^ b->neg) {
        if (a->neg) {
            const BIGNUM *tmp = a;
            a = b;
            b = tmp;
        }
        if (BN_ucmp(a, b) < 0) {
            if (!BN_usub(r, b, a))
                return 0;
            r->neg = 1;
        } else {
            if (!BN_usub(r, a, b))
                return 0;
            r->neg = 0;
        }
        return 1;
    }
    if (a->neg)
        r->neg = 1;
    else
        r->neg = 0;
    if (!BN_uadd(r, a, b))
        return 0;
    return 1;
}

int BN_uadd(BIGNUM *r, const BIGNUM *a, const BIGNUM *b)
{
    const u32 *src;
    int i;
    int size;
    u32 *dst;
    u32 carry;

    if (a->top < b->top) {
        const BIGNUM *tmp = a;
        a = b;
        b = tmp;
    }
    size = a->top;
    i = b->top;
    if (!bn_wexpand(r, size + 1))
        return 0;
    r->top = size;
    src = a->d;
    dst = r->d;
    carry = bn_add_words(dst, src, b->d, i);
    dst += i;
    src += i;

    /* Propagate through the longer operand. / 在较长操作数的高位继续传递进位。 */
    if (carry) {
        while (i < size) {
            u32 word;
            u32 *written;

            i++;
            word = *src++;
            written = dst;
            *dst++ = word + 1;
            if (*written >= word) {
                carry = 0;
                break;
            }
        }
        if (i >= size && carry) {
            *dst++ = 1;
            r->top++;
        }
    }
    if (dst != src) {
        while (i < size) {
            *dst++ = *src++;
            i++;
        }
    }
    return 1;
}

int BN_usub(BIGNUM *r, const BIGNUM *a, const BIGNUM *b)
{
    int count = b->top;
    int size = a->top;
    const u32 *right;
    u32 borrow;
    u32 x, y;
    const u32 *left;
    u32 *dst;
    int i;

    if (size < count)
        return 0;
    if (!bn_wexpand(r, size))
        return 0;
    left = a->d;
    right = b->d;
    dst = r->d;
    borrow = 0;
    for (i = 0; i < count; i++) {
        x = *left++;
        y = *right++;

        if (borrow) {
            borrow = x <= y;
            x = x - y - 1;
        } else {
            borrow = x < y;
            x -= y;
        }
        *dst++ = x;
    }
    if (borrow) {
        while (i < size) {
            i++;
            x = *left++;
            y = x - 1;
            *dst++ = y;
            if (x > y)
                break;
        }
    }

    /* Copy untouched high words only for a separate output. / 原地相减时无需复制高位。 */
    if (dst != left) {
        for (;;) {
            if (i++ >= size)
                break;
            dst[0] = left[0];
            if (i++ >= size)
                break;
            dst[1] = left[1];
            if (i++ >= size)
                break;
            dst[2] = left[2];
            if (i++ >= size)
                break;
            dst[3] = left[3];
            dst += 4;
            left += 4;
        }
    }
    r->top = size;
    bn_fix_top(r);
    return 1;
}

int BN_sub(BIGNUM *r, const BIGNUM *a, const BIGNUM *b)
{
    int add = 0;
    int negative = 0;
    int size;

    if (a->neg) {
        if (b->neg) {
            const BIGNUM *tmp = a;
            a = b;
            b = tmp;
        } else {
            add = 1;
            negative = 1;
        }
    } else if (b->neg) {
        add = 1;
    }
    if (add) {
        if (!BN_uadd(r, a, b))
            return 0;
        r->neg = negative;
        return 1;
    }
    size = a->top > b->top ? a->top : b->top;
    if (!bn_wexpand(r, size))
        return 0;
    if (BN_ucmp(a, b) < 0) {
        if (!BN_usub(r, b, a))
            return 0;
        r->neg = 1;
    } else {
        if (!BN_usub(r, a, b))
            return 0;
        r->neg = 0;
    }
    return 1;
}
