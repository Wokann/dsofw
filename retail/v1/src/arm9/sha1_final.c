#include "sha1.h"

static const u8 Sha1Padding[4] = { 0x80 };

static inline void WriteBigEndian(u8 *dst, u32 word)
{
    dst[0] = word >> 24;
    dst[1] = word >> 16;
    dst[2] = word >> 8;
    dst[3] = word;
}


void Sha1Final(u8 *out, struct Sha1Context *ctx)
{
    int i;
    u32 word;
    const u8 *p;
    u32 *block;

    p = Sha1Padding;
    block = ctx->block;
    i = (int)ctx->used >> 2;
    word = block[i];
    switch (ctx->used & 3) {
    case 0:
        word = (u32)*p++ << 24;
    case 1:
        word |= (u32)*p++ << 16;
    case 2:
        word |= (u32)*p++ << 8;
    case 3:
        word |= *p++;
    }
    block[i] = word;
    i++;

    /* Leave two words for the bit count. / 末块需留两个字保存比特数。 */
    if ((int)ctx->used >= 56) {
        for (; i < 16; ++i)
            block[i] = 0;
        ctx->transform(ctx, block, 64);
        i = 0;
    }
    for (; i < 14; ++i)
        block[i] = 0;
    block[14] = ctx->bitsHigh;
    block[15] = ctx->bitsLow;
    ctx->transform(ctx, block, 64);

    WriteBigEndian(out, ctx->state[0]);
    WriteBigEndian(out + 4, ctx->state[1]);
    WriteBigEndian(out + 8, ctx->state[2]);
    WriteBigEndian(out + 12, ctx->state[3]);
    WriteBigEndian(out + 16, ctx->state[4]);
    ctx->used = 0;
}
