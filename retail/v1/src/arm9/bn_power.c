#include "bignum.h"

int BN_mod_exp_recp(BIGNUM *r, const BIGNUM *a, const BIGNUM *p, const BIGNUM *m, BN_CTX *ctx)
{
    int i, j, bits, result = 0;
    int width, start, used = 0;
    int value, top, bottom;
    BIGNUM *square;
    BN_RECP_CTX recp;
    BIGNUM powers[16];

    bits = BN_num_bits(p);
    if (!a->top || (a->top == 1 && !a->d[0])) {
        BN_set_word(r, 0);
        return 1;
    }
    if (!p->top || (p->top == 1 && !p->d[0])) {
        BN_set_word(r, 1);
        return 1;
    }
    if (p->top == 1 && p->d[0] == 1) {
        BN_copy(r, a);
        return 1;
    }

    BN_RECP_CTX_init(&recp);
    do {
        if (BN_RECP_CTX_set(&recp, m, ctx) <= 0)
            break;
        BN_init(&powers[0]);
        used = 1;
        square = &ctx->bn[ctx->tos++];
        if (!BN_mod(&powers[0], a, m, ctx))
            break;
        if (!BN_mod_mul_reciprocal(square, &powers[0], &powers[0], &recp, ctx))
            break;

        if (bits <= 17)
            width = 1;
        else if (bits >= 256)
            width = 5;
        else if (bits >= 128)
            width = 4;
        else
            width = 3;
        j = 1 << (width - 1);
        for (i = 1; i < j; i++) {
            BN_init(&powers[i]);
            if (!BN_mod_mul_reciprocal(&powers[i], &powers[i - 1], square, &recp, ctx))
                goto end;
        }
        used = i;

        start = 1;
        top = bits - 1;
        if (!BN_set_word(r, 1))
            break;
        for (;;) {
            if (!BN_is_bit_set(p, top)) {
                if (!start) {
                    if (!BN_mod_mul_reciprocal(r, r, r, &recp, ctx))
                        goto end;
                }
                if (!top)
                    break;
                top--;
                continue;
            }

            value = 1;
            bottom = 0;
            for (i = 1; i < width; i++) {
                if (top - i < 0)
                    break;
                if (BN_is_bit_set(p, top - i)) {
                    value <<= i - bottom;
                    value |= 1;
                    bottom = i;
                }
            }
            j = bottom + 1;
            if (!start) {
                for (i = 0; i < j; i++) {
                    if (!BN_mod_mul_reciprocal(r, r, r, &recp, ctx))
                        goto end;
                }
            }
            if (!BN_mod_mul_reciprocal(r, r, &powers[value >> 1], &recp, ctx))
                goto end;
            top -= bottom + 1;
            start = 0;
            if (top < 0)
                break;
        }
        result = 1;
    } while (0);
end:
    ctx->tos--;
    for (i = 0; i < used; i++)
        BN_clear_free(&powers[i]);
    BN_RECP_CTX_free(&recp);
    return result;
}

/* A zero value with 255 shifts continues the count in the next pair.
 * 窗口值为零且移位数为 255 时，继续从下一对字节累加。 */
#define READ_WINDOW(window, value, shifts) do { \
    value = *window++;                          \
    shifts = *window++;                         \
    if (shifts == 255 && !value) {              \
        value = *window++;                      \
        while (*window == 255 && !value) {      \
            shifts += 256;                      \
            window++;                           \
            value = *window++;                  \
        }                                       \
        shifts += *window++ + 1;                \
    }                                           \
} while (0)

int BN_mod_exp_mont(BIGNUM *r, const BIGNUM *a, const BIGNUM *p, const BIGNUM *m, BN_CTX *ctx, BN_MONT_CTX *mont)
{
    int digits, result = 0, saved, count;
    int i, words, value, shifts, width;
    BIGNUM *table, *base, *work, *accumulator, *product;
    u32 *scratch, *acc;
    u32 n0, *modulus, *tmp;
    BN_MONT_CTX *mc;
    const unsigned char *window = 0;
    BN_PROGRESS *progress = 0;
    int step = 0;
    u32 *powers[16];

    if (!(m->d[0] & 1))
        return 0;
    saved = ctx->tos;
    if (!a->top || (a->top == 1 && !a->d[0])) {
        BN_set_word(r, 0);
        return 1;
    }
    if (!p->top || (p->top == 1 && !p->d[0])) {
        BN_set_word(r, 1);
        return 1;
    }
    if (p->top == 1 && p->d[0] == 1) {
        BN_copy(r, a);
        return 1;
    }

    do {
        mc = mont;
        if (!mc) {
            mc = BN_MONT_CTX_new();
            if (!mc)
                break;
            if (!BN_MONT_CTX_set(mc, m, ctx))
                break;
        }

        progress = ctx->progress;
        if (!bn_exp_window(p, &window, 0, ctx))
            break;
        ctx->tos++;
        count = window[3];
        width = window[2];
        digits = (width + 63) / width;
        window += 4;

        words = mc->N.top;
        if (a->top == words && a->d[words - 1] < m->d[words - 1]) {
            base = (BIGNUM *)a;
        } else if (a->top < words) {
            base = &ctx->bn[ctx->tos++];
            base->top = a->top;
            bn_expand_top(base, words);
            for (i = 0; i < a->top; i++)
                base->d[i] = a->d[i];
        } else {
            base = &ctx->bn[ctx->tos++];
            if (!BN_mod(base, a, m, ctx))
                break;
            bn_expand_top(base, words);
        }

        digits = count * words + (p->top * digits * 2 + 7) / 4;
        table = &ctx->bn[ctx->tos++];
        work = &ctx->bn[ctx->tos++];
        accumulator = &ctx->bn[ctx->tos++];
        product = &ctx->bn[ctx->tos++];
        if (!bn_wexpand(r, words))
            break;
        if (!bn_wexpand(work, 4 * words))
            break;
        if (!bn_wexpand(accumulator, 2 * words))
            break;
        if (!bn_wexpand(table, digits))
            break;
        if (!bn_wexpand(product, 2 * words))
            break;

        scratch = work->d;
        acc = accumulator->d;
        tmp = product->d;
        n0 = mc->n0;
        modulus = mc->N.d;

        /* Precompute odd powers from the square. / 用平方值递推各奇次幂。 */
        powers[0] = table->d;
        bn_mul_normal(tmp, base->d, words, mc->RR.d, words);
        bn_reduce_montgomery(powers[0], tmp, modulus, words, n0);
        if (count > 1) {
            bn_sqr_normal(tmp, powers[0], words, scratch);
            bn_reduce_montgomery(scratch, tmp, modulus, words, n0);
            for (i = 1; i < count; i++) {
                powers[i] = powers[i - 1] + words;
                bn_mul_normal(tmp, powers[i - 1], words, scratch, words);
                bn_reduce_montgomery(powers[i], tmp, modulus, words, n0);
            }
        }

        READ_WINDOW(window, value, shifts);
        CopySignatureBytes(acc, powers[value >> 1], sizeof(u32) * words);
        while (shifts) {
            if (progress) {
                int status = progress->notify(progress, 255, step);
                step++;
                if (status)
                    goto end;
            }
            if (ctx->flags & 0x4000)
                goto end;
            for (i = 0; i < shifts; i++) {
                bn_sqr_normal(tmp, acc, words, scratch);
                bn_reduce_montgomery(acc, tmp, modulus, words, n0);
            }
            READ_WINDOW(window, value, shifts);
            if (!value && !shifts)
                break;
            if (shifts || value != 1) {
                bn_mul_normal(tmp, acc, words, powers[value >> 1], words);
                bn_reduce_montgomery(acc, tmp, modulus, words, n0);
            } else {
                bn_mul_normal(tmp, acc, words, base->d, words);
                bn_reduce_montgomery(r->d, tmp, modulus, words, n0);
                goto done;
            }
        }

        for (i = words; i < 2 * words; i++)
            acc[i] = 0;
        bn_reduce_montgomery(r->d, acc, modulus, words, n0);
done:
        if (!(ctx->flags & 0x4000)) {
            r->top = words;
            bn_fix_top(r);
            result = 1;
        }
    } while (0);
end:
    if (progress && progress->notify(progress, 255, -1))
        result = 0;
    if (!mont && mc)
        BN_MONT_CTX_free(mc);
    ctx->tos = saved;
    return result;
}
