#include "bignum.h"

int BN_mod_mul_reciprocal(BIGNUM *r, const BIGNUM *a, const BIGNUM *b, BN_RECP_CTX *recp, BN_CTX *ctx)
{
    int result = 0;
    BIGNUM *t = &ctx->bn[ctx->tos++];

    do {
        if (b) {
            if (a == b) {
                if (!BN_sqr(t, a, ctx))
                    break;
            } else {
                if (!BN_mul(t, a, b, ctx))
                    break;
            }
        } else {
            t = (BIGNUM *)a;
        }
        /* The original routine ignores the division status here.
         * 原函数在此忽略除法的返回值。 */
        BN_div_recp(0, r, t, recp, ctx);
        result = 1;
    } while (0);

    ctx->tos--;
    return result;
}

static inline void CorrectQuotient(BIGNUM *q, BIGNUM *r, const BIGNUM *m,
                                    BN_RECP_CTX *recp, int *result)
{
    int i;

    /* Correct the estimated quotient, at most three times.
     * 按余数修正估算的商，最多三次。 */
    i = 0;
    while (BN_ucmp(r, &recp->N) >= 0) {
        if (i++ > 2)
            return;
        if (!BN_usub(r, r, &recp->N))
            return;
        if (!BN_add_word(q, 1))
            return;
    }

    r->neg = (r->top == 0 || (r->top == 1 && r->d[0] == 0)) ? 0 : m->neg;
    q->neg = m->neg ^ recp->N.neg;
    *result = 1;
}

int BN_div_recp(BIGNUM *q, BIGNUM *r, const BIGNUM *m, BN_RECP_CTX *recp, BN_CTX *ctx)
{
    int result = 0;
    int i, j, extra;
    BIGNUM *a, *b;
    int saved = ctx->tos;

    a = &ctx->bn[ctx->tos++];
    b = &ctx->bn[ctx->tos++];
    if (!q)
        q = &ctx->bn[ctx->tos++];
    if (!r)
        r = &ctx->bn[ctx->tos++];

    if (BN_ucmp(m, &recp->N) < 0) {
        BN_set_word(q, 0);
        BN_copy(r, m);
        ctx->tos = saved;
        return 1;
    }

    /* Reuse the cached reciprocal until the required precision changes.
     * 仅在所需精度变化时重新计算倒数。 */
    i = BN_num_bits(m);
    j = recp->num_bits * 2;
    if (j > i) {
        i = j;
        extra = 0;
    } else {
        extra = (i - j) / 2;
    }
    j = i / 2;
    if (i != recp->shift)
        recp->shift = BN_reciprocal(&recp->Nr, &recp->N, i, ctx);

    do {
        if (!BN_rshift(a, m, j - extra))
            break;
        if (!BN_mul(b, a, &recp->Nr, ctx))
            break;
        if (!BN_rshift(q, b, j + extra))
            break;
        q->neg = 0;
        if (!BN_mul(b, &recp->N, q, ctx))
            break;
        if (!BN_usub(r, m, b))
            break;
        r->neg = 0;

        CorrectQuotient(q, r, m, recp, &result);
    } while (0);

    ctx->tos = saved;
    return result;
}

int BN_reciprocal(BIGNUM *r, const BIGNUM *m, int bits, BN_CTX *ctx)
{
    BIGNUM t;
    int result = -1;

    BN_init(&t);
    BN_set_word(&t, 0);
    if (BN_set_bit(&t, bits) && BN_div(r, 0, &t, m, ctx))
        result = bits;
    BN_free(&t);
    return result;
}
