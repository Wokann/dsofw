#include "bignum.h"

extern const unsigned char Exponent65537[12], Exponent17[12], Exponent3[12];
extern const unsigned char *WindowShifts[7];

static int bn_build_window(unsigned char *out, const BIGNUM *p, int width);

void bn_reduce_montgomery(u32 *r, u32 *a, const u32 *n, int count, u32 n0)
{
    u32 carry = 0;
    int i;
    u32 *high = a + count;

    for (i = 0; i < count; i++) {
        u32 word = *a * n0;
        u32 sum = bn_mul_add_words(a, n, count, word);

        sum += carry;
        carry = sum < carry;
        *high += sum;
        if (*high < sum)
            carry++;
        a++;
        high++;
    }

    /* Compare from the most significant word before the final subtraction.
     * 从高位开始比较，确定是否需要再减一次模数。 */
    i = count - 1;
    if (!carry) {
        if (a[i] == n[i]) {
            while (i > 0) {
                if (a[i] != n[i])
                    break;
                i--;
            }
        }
        carry = a[i] >= n[i];
    }
    if (carry) {
        bn_sub_words(r, a, n, count);
    } else {
        for (i = 0; i < count; i++) {
            *r = *a;
            a++;
            r++;
        }
    }
}

static u32 bn_inverse_word(u32 n)
{
    u32 b = -n % n;
    u32 a = n;
    u32 x = 0, y = 1;
    int sign = -1;

    while (b != 0) {
        u32 rem = a % b;
        u32 next = a / b;

        next = x + next * y;
        x = y;
        y = next;
        a = b;
        b = rem;
        sign = -sign;
    }
    if (sign < 0)
        x = n - x;
    return a == 1 ? x % n : 0;
}

int bn_exp_window(const BIGNUM *p, const unsigned char **out, int unused, BN_CTX *ctx)
{
    const unsigned char *window = 0;
    int bits = p->top * BN_BITS2;
    int width, entries, digits, size;
    BIGNUM *tmp = &ctx->bn[ctx->tos];

    if (!p->top)
        return 0;
    if (p->top == 1) {
        if (p->top == 1 && p->d[0] == 65537)
            window = Exponent65537;
        else if (p->d[0] == 17 && p->top == 1)
            window = Exponent17;
        else if (p->d[0] == 3 && p->top == 1)
            window = Exponent3;
        width = 1;
        entries = 1;
        digits = 32;
    } else if (bits >= 256) {
        width = 5;
        entries = 16;
        digits = 7;
    } else if (bits >= 128) {
        width = 4;
        entries = 8;
        digits = 8;
    } else {
        width = 3;
        entries = 4;
        digits = 11;
    }

    size = (p->top * digits * 2 + 7) / 4;
    if (!window) {
        unsigned char *buf;

        if (!bn_wexpand(tmp, size))
            return 0;
        buf = (unsigned char *)tmp->d;
        window = buf;
        size = bn_build_window(buf + 4, p, width) + 2;
        buf[0] = size >> 8;
        buf[1] = size;
        buf[2] = width;
        buf[3] = entries;
    } else {
        size = 8;
    }
    *out = window;
    return size + 2;
}

static int bn_build_window(unsigned char *out, const BIGNUM *p, int width)
{
    u32 mask;
    const unsigned char *shifts;
    unsigned char *end;
    u32 offset, high, low, value, step, run;
    const u32 *src;
    int left, size;

    if (width > 6)
        width = 6;
    shifts = WindowShifts[width];
    mask = (1 << width) - 1;
    offset = 0;
    end = out + (((p->top * BN_BITS2 + width - 1) / width) * 2 + 2);
    high = 0;
    *end-- = 0;
    *end-- = 0;

    left = p->top;
    src = p->d;
    value = low = *src++;
    if (left > 1)
        high = *src++;

    /* Read low bits first and write the pairs backwards.
     * 从低位取数，倒序写入窗口值和移位数。 */
    run = 0;
    for (;;) {
        for (;;) {
            value &= mask;
            step = shifts[value];
            if (!step)
                break;
            run += step;
            offset += step;
            if (offset >= BN_BITS2) {
                if (left <= 1)
                    break;
                left--;
                low = high;
                if (left <= 1)
                    high = 0;
                else
                    high = *src++;
                offset -= BN_BITS2;
            }
            if (!offset)
                value = low;
            else
                value = (low >> offset) | (high << (BN_BITS2 - offset));
        }
        if (!value)
            break;
        *end-- = run;
        *end-- = value;
        if (run >= 256) {
            while (run >= 256) {
                *end-- = 255;
                *end-- = 0;
                run -= 256;
            }
        }
        run = width;
        offset += run;
        if (offset >= BN_BITS2) {
            if (left <= 1)
                break;
            left--;
            low = high;
            if (left <= 1)
                high = 0;
            else
                high = *src++;
            offset -= BN_BITS2;
        }
        if (!offset)
            value = low;
        else
            value = (low >> offset) | (high << (BN_BITS2 - offset));
    }

    /* Move the finished sequence to the front. / 将有效序列移至缓冲区开头。 */
    end++;
    size = 2;
    while (end[0] || end[1]) {
        out[0] = end[0];
        out[1] = end[1];
        out += 2;
        end += 2;
        size += 2;
    }
    out[0] = 0;
    out[1] = 0;
    return size;
}

int BN_MONT_CTX_set(BN_MONT_CTX *mont, const BIGNUM *mod, BN_CTX *ctx)
{
    BIGNUM *rr;
    BIGNUM t;
    u32 word, high, low;

    if (!mod->top)
        return 0;
    rr = &mont->RR;
    if (!BN_copy(&mont->N, mod))
        return 0;
    BN_init(&t);
    mont->use_word = 1;
    mont->modulusWords = (BN_num_bits(mod) + BN_BITS2 - 1) / BN_BITS2;
    if (!BN_set_word(rr, 0))
        return 0;
    do {
        if (!BN_set_bit(rr, BN_BITS2))
            break;
        word = mod->d[0];
        if (!BN_set_word(&t, bn_inverse_word(word)))
            break;
        if (!BN_lshift(&t, &t, BN_BITS2))
            break;
        if (t.top != 0 && (t.top != 1 || t.d[0] != 0)) {
            BN_sub_word(&t, 1);
        } else if (!BN_set_word(&t, ~0UL)) {
            break;
        }
        low = t.top >= 1 ? t.d[0] : 0;
        high = t.top >= 2 ? t.d[1] : 0;
        mont->n0 = bn_div_words(high, low, word);

        /* RR holds the squared radix modulo N. / RR 保存基数平方对 N 取模的结果。 */
        BN_set_word(&mont->RR, 0);
        if (!BN_set_bit(&mont->RR, mont->modulusWords * 2 * BN_BITS2))
            break;
        BN_mod(&mont->RR, &mont->RR, &mont->N, ctx);
        bn_expand_top(&mont->RR, mont->modulusWords);
    } while (0);

    BN_free(&t);
    return 1;
}
