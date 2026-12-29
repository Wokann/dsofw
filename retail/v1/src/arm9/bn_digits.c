#include "bignum.h"

/* Split each word into 16-bit halves and accumulate the cross products.
 * 把两个操作数拆成高低半字，分两次处理交叉项的进位。 */
static inline void MultiplyWord(u32 *dst, u32 word, u32 low, u32 high, u32 *carry, int add)
{
    u32 lo = word & 0xffff;
    u32 hi = (word >> 16) & 0xffff;
    u32 cross = high * lo;
    u32 lower = lo * low;
    u32 other = low * hi;
    u32 upper = hi * high;

    cross += other;
    if (cross < other)
        upper += 0x10000;
    upper += (cross >> 16) & 0xffff;
    cross = (cross & 0xffff) << 16;
    lower += cross;
    if (lower < cross)
        upper++;

    u32 result = lower + *carry;
    if (result < *carry)
        upper++;
    if (add) {
        result += *dst;
        if (result < *dst)
            upper++;
    }
    *carry = upper;
    *dst = result;
}

u32 bn_mul_add_words(u32 *r, const u32 *a, int count, u32 word)
{
    u32 low, high, carry = 0;

    if (count <= 0)
        return 0;
    low = word & 0xffff;
    high = (word >> 16) & 0xffff;
    for (;;) {
        MultiplyWord(r, a[0], low, high, &carry, 1);
        if (--count == 0)
            break;
        MultiplyWord(r + 1, a[1], low, high, &carry, 1);
        if (--count == 0)
            break;
        MultiplyWord(r + 2, a[2], low, high, &carry, 1);
        if (--count == 0)
            break;
        MultiplyWord(r + 3, a[3], low, high, &carry, 1);
        if (--count == 0)
            break;
        a += 4;
        r += 4;
    }
    return carry;
}

u32 bn_mul_words(u32 *r, const u32 *a, int count, u32 word)
{
    u32 carry = 0;
    u32 low, high;

    if (count <= 0)
        return 0;
    low = word & 0xffff;
    high = (word >> 16) & 0xffff;
    for (;;) {
        MultiplyWord(r, a[0], low, high, &carry, 0);
        if (--count == 0)
            break;
        MultiplyWord(r + 1, a[1], low, high, &carry, 0);
        if (--count == 0)
            break;
        MultiplyWord(r + 2, a[2], low, high, &carry, 0);
        if (--count == 0)
            break;
        MultiplyWord(r + 3, a[3], low, high, &carry, 0);
        if (--count == 0)
            break;
        a += 4;
        r += 4;
    }
    return carry;
}

static inline void SquareWord(u32 *dst, u32 word)
{
    u32 lo = word & 0xffff;
    u32 hi = (word >> 16) & 0xffff;
    u32 cross = lo * hi;
    u32 low = lo * lo;
    u32 high = hi * hi;

    high += (cross & 0xffff8000) >> 15;
    cross = (cross & 0xffff) << 17;
    low += cross;
    if (low < cross)
        high++;
    dst[0] = low;
    dst[1] = high;
}

void bn_sqr_words(u32 *r, const u32 *a, int count)
{
    if (count <= 0)
        return;
    for (;;) {
        SquareWord(r, a[0]);
        if (--count == 0)
            break;
        SquareWord(r + 2, a[1]);
        if (--count == 0)
            break;
        SquareWord(r + 4, a[2]);
        if (--count == 0)
            break;
        SquareWord(r + 6, a[3]);
        if (--count == 0)
            break;
        a += 4;
        r += 8;
    }
}

u32 bn_add_words(u32 *dst, const u32 *a, const u32 *b, int count)
{
    u32 carry, sum, partial;

    if (count <= 0)
        return 0;
    carry = 0;
    for (;;) {
        partial = a[0] + carry;
        carry = partial < carry;
        sum = partial + b[0];
        carry += sum < partial;
        dst[0] = sum;
        if (--count <= 0)
            break;
        partial = a[1] + carry;
        carry = partial < carry;
        sum = partial + b[1];
        carry += sum < partial;
        dst[1] = sum;
        if (--count <= 0)
            break;
        partial = a[2] + carry;
        carry = partial < carry;
        sum = partial + b[2];
        carry += sum < partial;
        dst[2] = sum;
        if (--count <= 0)
            break;
        partial = a[3] + carry;
        carry = partial < carry;
        sum = partial + b[3];
        carry += sum < partial;
        dst[3] = sum;
        if (--count <= 0)
            break;
        a += 4;
        b += 4;
        dst += 4;
    }
    return carry;
}

static inline u32 SubtractWord(u32 *dst, const u32 *a, const u32 *b, u32 borrow)
{
    u32 x, y;

    x = *a;
    y = *b;
    *dst = x - y - borrow;
    /* Equal words propagate the incoming borrow. / 两字相等时沿用低位借位。 */
    if (x != y)
        borrow = x < y;
    return borrow;
}

u32 bn_sub_words(u32 *dst, const u32 *a, const u32 *b, int count)
{
    u32 borrow;

    if (count <= 0)
        return 0;
    borrow = 0;
    for (;;) {
        borrow = SubtractWord(dst, a, b, borrow);
        if (--count <= 0)
            break;
        borrow = SubtractWord(dst + 1, a + 1, b + 1, borrow);
        if (--count <= 0)
            break;
        borrow = SubtractWord(dst + 2, a + 2, b + 2, borrow);
        if (--count <= 0)
            break;
        borrow = SubtractWord(dst + 3, a + 3, b + 3, borrow);
        if (--count <= 0)
            break;
        a += 4;
        b += 4;
        dst += 4;
    }
    return borrow;
}
