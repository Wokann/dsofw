#include "bignum.h"

extern const signed char NibbleBits[16];

#define bn_expand(a, bits) \
    (((bits) + BN_BITS2 - 1) / BN_BITS2 <= (a)->dmax ? (a) \
        : bn_expand2((a), (bits) / BN_BITS2 + 1))

int BN_num_bits_word(u32 word)
{
    int shift;

    if (word & 0xffff0000) {
        if (word & 0xff000000)
            shift = 24;
        else
            shift = 16;
    } else if (word & 0xff00) {
        shift = 8;
    } else {
        shift = 0;
    }
    word >>= shift;
    if (word & 0xf0)
        return NibbleBits[word >> 4] + shift + 4;
    return NibbleBits[word] + shift;
}

int BN_num_bits(const BIGNUM *a)
{
    int i;

    if (!a->top)
        return 0;
    i = a->top - 1;
    return i * BN_BITS2 + BN_num_bits_word(a->d[i]);
}

void BN_clear_free(BIGNUM *a)
{
    if (a) {
        BN_clear(a);
        BN_free(a);
    }
}

void BN_free(BIGNUM *a)
{
    if (a) {
        if (a->d && !(a->flags & BN_FLG_STATIC_DATA))
            FreeSignatureBlock(a->d);
        a->flags |= BN_FLG_FREE;
        if (a->flags & BN_FLG_MALLOCED)
            FreeSignatureBlock(a);
    }
}

void bn_expand_top(BIGNUM *a, int words)
{
    if (a->top < words) {
        int i;

        bn_wexpand(a, words);
        if (a->d) {
            for (i = a->top; i < words; i++)
                a->d[i] = 0;
        }
    }
}

void bn_fix_top(BIGNUM *a)
{
    if (a->top > 0) {
        /* V1 steps past the first word after the last read. / 最后一次读取后地址仍会递减。 */
        u32 addr = (u32)&a->d[a->top - 1];

        while (a->top > 0) {
            u32 word = *(u32 *)addr;

            addr -= sizeof(u32);
            if (word)
                break;
            a->top--;
        }
    }
}

void BN_init(BIGNUM *a)
{
    FillSignatureBytes(a, 0, sizeof(*a));
}

BIGNUM *BN_new(void)
{
    BIGNUM *a = AllocSignatureBlock(sizeof(*a));

    if (!a)
        return 0;
    a->flags = BN_FLG_MALLOCED;
    a->top = 0;
    a->neg = 0;
    a->dmax = 0;
    a->d = 0;
    return a;
}

BN_CTX *BN_CTX_new(void)
{
    BN_CTX *ctx = AllocSignatureBlock(sizeof(*ctx));

    if (!ctx)
        return 0;
    BN_CTX_init(ctx);
    ctx->flags = BN_FLG_MALLOCED;
    return ctx;
}

void BN_CTX_init(BN_CTX *ctx)
{
    FillSignatureBytes(ctx, 0, sizeof(*ctx));
    ctx->tos = 0;
    ctx->flags = 0;
}

void BN_CTX_free(BN_CTX *ctx)
{
    int i;

    /* V1 clears 12 of the 13 slots. V1 只清理前 12 个临时对象。 */
    for (i = 0; i < BN_CTX_NUM; i++)
        BN_clear_free(&ctx->bn[i]);
    if (ctx->flags & BN_FLG_MALLOCED)
        FreeSignatureBlock(ctx);
}

BIGNUM *bn_expand2(BIGNUM *a, int words)
{
    if (words > a->dmax) {
        u32 *data;

        if (a->flags & BN_FLG_STATIC_DATA)
            return 0;
        data = AllocSignatureBlock((words + 1) * sizeof(u32));
        if (!data)
            return 0;
        if (a->d) {
            CopySignatureBytes(data, a->d, a->top * sizeof(u32));
            FreeSignatureBlock(a->d);
        }
        a->d = data;
        a->dmax = words;
    }
    return a;
}

BIGNUM *BN_copy(BIGNUM *dst, const BIGNUM *src)
{
    if (dst == src)
        return dst;
    if (!bn_wexpand(dst, src->top))
        return 0;
    CopySignatureBytes(dst->d, src->d, src->top * sizeof(u32));
    dst->top = src->top;
    if (!dst->top && dst->d)
        dst->d[0] = 0;
    dst->neg = src->neg;
    return dst;
}

void BN_clear(BIGNUM *a)
{
    if (a->d)
        FillSignatureBytes(a->d, 0, a->dmax * sizeof(u32));
    a->top = 0;
    a->neg = 0;
}

int BN_set_word(BIGNUM *a, u32 word)
{
    if (!bn_expand(a, BN_BITS2))
        return 0;
    a->neg = 0;
    a->top = 0;
    a->d[0] = word;
    if (a->d[0])
        a->top = 1;
    return 1;
}

BIGNUM *BN_bin2bn(const unsigned char *src, u32 len, BIGNUM *a)
{
    u32 word, i, pos;
    int bits;

    if (!a)
        a = BN_new();
    if (!a)
        return 0;
    word = 0;
    if (!len) {
        a->top = 0;
        return a;
    }
    bits = (len + 2) * 8;
    if (!bn_expand(a, bits))
        return 0;
    i = (len - 1) / BN_BYTES + 1;
    pos = (len - 1) % BN_BYTES;
    a->top = i;
    while (len--) {
        word = (word << 8) | *src++;
        if (pos-- == 0) {
            a->d[--i] = word;
            word = 0;
            pos = BN_BYTES - 1;
        }
    }
    bn_fix_top(a);
    return a;
}

int BN_bn2bin(const BIGNUM *a, unsigned char *out)
{
    int len = (BN_num_bits(a) + 7) / 8;
    int i = len;

    while (i-- > 0)
        *out++ = a->d[i / BN_BYTES] >> (8 * (i % BN_BYTES));
    return len;
}
