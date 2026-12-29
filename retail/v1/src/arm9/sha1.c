#include "sha1.h"

void Sha1Init(struct Sha1Context *ctx)
{
    ctx->state[0] = 0x67452301;
    ctx->state[1] = 0xefcdab89;
    ctx->state[2] = 0x98badcfe;
    ctx->state[3] = 0x10325476;
    ctx->state[4] = 0xc3d2e1f0;
    ctx->bitsLow = 0;
    ctx->bitsHigh = 0;
    ctx->used = 0;
    ctx->transform = Sha1Transform;
}

static inline u32 CompleteWord(const u8 **src, u32 word, int offset)
{
    /* Each case consumes the remaining bytes. / 从当前偏移开始补齐余下的字节。 */
    switch (offset) {
    case 0:
        word = (u32)*(*src)++ << 24;
    case 1:
        word |= (u32)*(*src)++ << 16;
    case 2:
        word |= (u32)*(*src)++ << 8;
    case 3:
        word |= *(*src)++;
    }
    return word;
}

static inline u32 ReadBigEndian(const u8 **src)
{
    u32 word = (u32)*(*src)++ << 24;

    word |= (u32)*(*src)++ << 16;
    word |= (u32)*(*src)++ << 8;
    word |= *(*src)++;
    return word;
}

void Sha1Update(struct Sha1Context *ctx, const void *src, u32 size)
{
    const u8 *p = src;
    u32 *block;
    u32 word;
    int i, offset, words;

    if (!size)
        return;
    word = ctx->bitsLow + (size << 3);
    if (word < ctx->bitsLow)
        ctx->bitsHigh++;
    ctx->bitsHigh += size >> 29;
    ctx->bitsLow = word;

    /* Finish the buffered block first. / 先处理缓冲区中未满的分组。 */
    if (ctx->used) {
        block = ctx->block;
        i = (int)ctx->used >> 2;
        offset = ctx->used & 3;
        if (ctx->used + size >= 64) {
            word = CompleteWord(&p, block[i], offset);
            block[i++] = word;
            for (; i < 16; i++) {
                block[i] = ReadBigEndian(&p);
            }
            size -= 64 - ctx->used;
            ctx->transform(ctx, block, 64);
            ctx->used = 0;
        } else {
            ctx->used += size;
            if (offset + size < 4) {
                word = block[i];
                switch (offset) {
                case 0:
                    word = (u32)*p++ << 24;
                    if (!--size)
                        break;
                case 1:
                    word |= (u32)*p++ << 16;
                    if (!--size)
                        break;
                case 2:
                    word |= (u32)*p++ << 8;
                }
                block[i] = word;
                return;
            }
            words = (int)ctx->used >> 2;
            int last = ctx->used & 3;
            word = CompleteWord(&p, block[i], offset);
            block[i++] = word;
            for (; i < words; i++) {
                block[i] = ReadBigEndian(&p);
            }
            if (last) {
                word = 0;
                p += last;
                switch (last) {
                case 3:
                    word = (u32)*--p << 8;
                case 2:
                    word |= (u32)*--p << 16;
                case 1:
                    word |= (u32)*--p << 24;
                }
                block[i] = word;
            }
            return;
        }
    }

    block = ctx->block;
    while (size >= 64) {
        i = 4;
        do {
            *block++ = ReadBigEndian(&p);
            *block++ = ReadBigEndian(&p);
            *block++ = ReadBigEndian(&p);
            *block++ = ReadBigEndian(&p);
        } while (--i > 0);
        block = ctx->block;
        ctx->transform(ctx, block, 64);
        size -= 64;
    }

    /* Keep the last partial word in big-endian order. / 尾部不足一字的字节按大端排列。 */
    ctx->used = size;
    words = (int)size >> 2;
    for (i = 0; i < words; i++) {
        block[i] = ReadBigEndian(&p);
    }
    word = 0;
    offset = size & 3;
    p += offset;
    switch (offset) {
    case 3:
        word = (u32)*--p << 8;
    case 2:
        word |= (u32)*--p << 16;
    case 1:
        word |= (u32)*--p << 24;
    }
    block[i] = word;
}
