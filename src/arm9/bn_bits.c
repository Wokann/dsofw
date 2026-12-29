#include "bignum.h"

int BN_ucmp(const BIGNUM *a, const BIGNUM *b)
{
    int i = a->top;
    int diff = i - b->top;
    const u32 *left, *right;

    if (diff)
        return diff;
    left = a->d;
    right = b->d;
    for (i = a->top - 1; i >= 0; --i) {
        u32 x = left[i];
        u32 y = right[i];

        if (x != y)
            return x > y ? 1 : -1;
    }
    return 0;
}

int BN_set_bit(BIGNUM *a, int n)
{
    int i = n / BN_BITS2;
    int bit = n % BN_BITS2;
    int j;

    if (a->top <= i) {
        if (!bn_wexpand(a, i + 1))
            return 0;
        for (j = a->top; j < i + 1; j++)
            a->d[j] = 0;
        a->top = i + 1;
    }
    a->d[i] |= 1UL << bit;
    return 1;
}

int BN_is_bit_set(const BIGNUM *a, int n)
{
    int i, bit;

    if (n < 0)
        return 0;
    i = n / BN_BITS2;
    bit = n % BN_BITS2;
    if (a->top <= i)
        return 0;
    return (a->d[i] & (1UL << bit)) != 0;
}
