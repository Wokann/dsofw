#include "bignum.h"

int BN_mod(BIGNUM *r, const BIGNUM *a, const BIGNUM *m, BN_CTX *ctx)
{
    return BN_div(0, r, a, m, ctx);
}

int BN_mod_exp(BIGNUM *r, const BIGNUM *a, const BIGNUM *p, const BIGNUM *m, BN_CTX *ctx)
{
    /* Select by modulus parity. / 按模数奇偶选择处理路径。 */
    if (m->top > 0 && (m->d[0] & 1))
        return BN_mod_exp_mont(r, a, p, m, ctx, 0);
    return BN_mod_exp_recp(r, a, p, m, ctx);
}
