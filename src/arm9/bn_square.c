#include "bignum.h"

int BN_sqr(BIGNUM *r, const BIGNUM *a, BN_CTX *ctx)
{
    int count, size;
    BIGNUM *scratch = &ctx->bn[ctx->tos];
    BIGNUM *out;
    u32 tmp4[8];
    u32 tmp8[16];

    if (a != r)
        out = r;
    else
        out = &ctx->bn[ctx->tos + 1];
    count = a->top;
    if (count <= 0) {
        r->top = 0;
        return 1;
    }
    size = count * 2;
    if (!bn_wexpand(out, size))
        return 0;
    out->top = size;
    out->neg = 0;
    if (count == 4) {
        bn_sqr_normal(out->d, a->d, 4, tmp4);
    } else if (count == 8) {
        bn_sqr_normal(out->d, a->d, 8, tmp8);
    } else {
        if (!bn_wexpand(scratch, size))
            return 0;
        bn_sqr_normal(out->d, a->d, count, scratch->d);
    }
    if (size > 0 && out->d[size - 1] == 0)
        out->top--;
    if (out != r)
        BN_copy(r, out);
    return 1;
}

void bn_sqr_normal(u32 *r, const u32 *a, int count, u32 *scratch)
{
    int size = count * 2;
    const u32 *src = a;
    int n, i;
    u32 *dst;

    r[0] = r[size - 1] = 0;
    dst = r + 1;
    n = count;
    if (--n > 0) {
        u32 word = *src++;
        dst[n] = bn_mul_words(dst, src, n, word);
        dst += 2;
    }
    for (i = count - 2; i > 0; i--) {
        u32 word;
        n--;
        word = *src++;
        dst[n] = bn_mul_add_words(dst, src, n, word);
        dst += 2;
    }

    /* Double the cross terms, then add the individual word squares.
     * 交叉项加倍后，再加上每个字自身的平方。 */
    bn_add_words(r, r, r, size);
    bn_sqr_words(scratch, a, count);
    bn_add_words(r, r, scratch, size);
}
