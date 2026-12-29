#include "bignum.h"

int BN_mul(BIGNUM *r, const BIGNUM *a, const BIGNUM *b, BN_CTX *ctx)
{
    BIGNUM *out;
    int size;
    int na = a->top;
    int nb = b->top;
    int negative;

    if (!na || !nb) {
        BN_set_word(r, 0);
        return 1;
    }
    size = na + nb;
    negative = a->neg ^ b->neg;

    /* Use a temporary when the product would overwrite an input. / 原地相乘时先用临时空间。 */
    if (r == a || r == b)
        out = &ctx->bn[ctx->tos + 1];
    else
        out = r;
    if (!bn_wexpand(out, size))
        return 0;
    out->top = size;
    bn_mul_normal(out->d, a->d, na, b->d, nb);
    r->neg = negative;
    bn_fix_top(out);
    if (r != out)
        BN_copy(r, out);
    return 1;
}

void bn_mul_normal(u32 *r, const u32 *a, int na, const u32 *b, int nb)
{
    u32 *high;

    if (na < nb) {
        int count = na;
        const u32 *tmp;
        na = nb;
        nb = count;
        tmp = a;
        a = b;
        b = tmp;
    }

    /* Each partial product appends its carry at the high end. / 每轮将进位写到部分积的高端。 */
    high = r + na;
    high[0] = bn_mul_words(r, a, na, b[0]);
    for (;;) {
        if (--nb <= 0)
            break;
        high[1] = bn_mul_add_words(r + 1, a, na, b[1]);
        if (--nb <= 0)
            break;
        high[2] = bn_mul_add_words(r + 2, a, na, b[2]);
        if (--nb <= 0)
            break;
        high[3] = bn_mul_add_words(r + 3, a, na, b[3]);
        if (--nb <= 0)
            break;
        high[4] = bn_mul_add_words(r + 4, a, na, b[4]);
        high += 4;
        r += 4;
        b += 4;
    }
}
