#include "bignum.h"

static inline void EstimateProduct(u32 *outLow, u32 *outHigh, u32 divisorHigh, u32 divisorLow, u32 qLow, u32 qHigh)
{
    u32 cross = qHigh * divisorLow;
    u32 lower = divisorLow * qLow;
    u32 other = qLow * divisorHigh;
    u32 upper = divisorHigh * qHigh;

    cross += other;
    if (cross < other)
        upper += 0x10000;
    upper += (cross >> 16) & 0xffff;
    cross = (cross & 0xffff) << 16;
    lower += cross;
    if (lower < cross)
        upper++;
    *outLow = lower;
    *outHigh = upper;
}

int BN_div(BIGNUM *quot, BIGNUM *rem, const BIGNUM *a, const BIGNUM *b, BN_CTX *ctx)
{
    int shift, i, loop;
    BIGNUM *tmp, *num, *div;
    u32 *rp, *np;
    u32 d0, d1;
    int n, m;
    BIGNUM window;

    if (b->top == 0 || (b->top == 1 && b->d[0] == 0))
        return 0;
    if (BN_ucmp(a, b) < 0) {
        if (rem && !BN_copy(rem, a))
            return 0;
        if (quot)
            BN_set_word(quot, 0);
        return 1;
    }

    tmp = &ctx->bn[ctx->tos];
    tmp->neg = 0;
    num = &ctx->bn[ctx->tos + 1];
    div = &ctx->bn[ctx->tos + 2];
    if (!quot)
        quot = &ctx->bn[ctx->tos + 3];

    /* Normalize the divisor and leave one extra word in the dividend.
     * 将除数最高有效位移至字首，被除数多留一个字。 */
    shift = BN_BITS2 - BN_num_bits(b) % BN_BITS2;
    if (!BN_lshift(div, b, shift))
        return 0;
    div->neg = 0;
    if (!BN_lshift(num, a, shift + BN_BITS2))
        return 0;
    num->neg = 0;
    n = div->top;
    m = num->top;
    loop = m - n;

    /* The window shares the dividend storage. / 窗口与被除数共用数据区。 */
    BN_init(&window);
    window.d = num->d + loop;
    window.top = n;
    window.dmax = num->dmax + 1;

    d0 = div->d[n - 1];
    d1 = n == 1 ? 0 : div->d[n - 2];
    np = &num->d[m - 1];
    do {
        if (!bn_wexpand(quot, loop + 1))
            break;
        quot->neg = a->neg ^ b->neg;
        quot->top = loop;
        rp = &quot->d[loop - 1];
        if (!bn_wexpand(tmp, n + 1))
            break;
        if (BN_ucmp(&window, div) >= 0) {
            if (!BN_usub(&window, &window, div))
                break;
            *rp = 1;
            quot->d[quot->top - 1] = 1;
        } else {
            quot->top--;
        }
        rp--;

        for (i = 0; i < loop - 1; i++) {
            u32 q, n0, n1;
            int j;
            u32 d1Low = d1 & 0xffff;
            u32 d1High = (d1 >> 16) & 0xffff;
            u32 d0Low = d0 & 0xffff;

            window.d--;
            window.top++;
            n0 = np[0];
            n1 = np[-1];
            if (n0 == d0)
                q = ~0UL;
            else
                q = bn_div_words(n0, n1, d0);

            /* Check the trial quotient against the two leading divisor words.
             * 用除数的最高两字复核试商。 */
            for (;;) {
                u32 l, h, t2, t1, lo, hi;

                lo = q & 0xffff;
                hi = (q >> 16) & 0xffff;

                EstimateProduct(&l, &h, d1High, d1Low, lo, hi);
                EstimateProduct(&t2, &t1, (d0 >> 16) & 0xffff, d0Low, lo, hi);
                if ((t2 = n1 - t2) > n1)
                    t1++;
                t1 = n0 - t1;
                if (t1 != 0)
                    break;
                if (h < t2 || (h == t2 && l <= np[-2]))
                    break;
                q--;
            }

            tmp->d[n] = bn_mul_words(tmp->d, div->d, n, q);
            for (j = n + 1; j > 0; j--) {
                if (tmp->d[j - 1])
                    break;
            }
            tmp->top = j;
            j = window.top;
            BN_sub(&window, &window, tmp);
            num->top = num->top + window.top - j;
            if (window.neg) {
                q--;
                j = window.top;
                BN_add(&window, &window, div);
                num->top += window.top - j;
            }
            *rp-- = q;
            np--;
        }

        bn_fix_top(num);
        if (rem) {
            int neg = a->neg;

            shift += BN_BITS2;
            if (!BN_rshift(rem, num, shift))
                return 0;
            rem->neg = neg;
        }
        return 1;
    } while (0);

    return 0;
}
