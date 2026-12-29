#include "sha1.h"

#define ROL(x, n) (((x) << (n)) | ((x) >> (32 - (n))))

#define ADVANCE_STATE() \
    do {                \
        b = ROL(b, 30); \
        e = d;          \
        d = c;          \
        c = b;          \
        b = a;          \
        a = t;          \
    } while (0)

void Sha1Transform(struct Sha1Context *ctx, const void *src, u32 size)
{
    const u32 *data = src;
    const u32 *lag3, *lag14, *lag8;
    int i;
    const u32 *lag16;
    u32 a, b, c, d, e, t;
    u32 w[16];

    a = ctx->state[0];
    b = ctx->state[1];
    c = ctx->state[2];
    d = ctx->state[3];
    e = ctx->state[4];

    for (;;) {
        for (i = 0; i < 16; i++) {
            t = (d ^ (b & (c ^ d))) + (e + data[i] + 0x5a827999u + ROL(a, 5));
            ADVANCE_STATE();
        }

        /* W[i-3], W[i-8], W[i-14] and W[i-16] switch to the ring as each reaches W[16].
         * 四个回溯位置各自在读到 W[16] 时由输入块切换到环形缓冲区。 */
        lag3 = data;
        for (i = 16; i < 20; i++) {
            if (i == 19)
                lag3 = w;
            t = data[i & 15] ^ data[(i + 2) & 15] ^ data[(i + 8) & 15] ^ lag3[(i + 13) & 15];
            w[i & 15] = t = ROL(t, 1);
            t = t + (e + 0x5a827999u + ROL(a, 5) + (d ^ (b & (c ^ d))));
            ADVANCE_STATE();
        }

        lag16 = lag14 = lag8 = data;
        for (i = 20; i < 40; i++) {
            if (i == 24)
                lag8 = w;
            if (i == 30)
                lag14 = w;
            if (i == 32)
                lag16 = w;
            t = lag16[i & 15] ^ lag14[(i + 2) & 15] ^ lag8[(i + 8) & 15] ^ w[(i + 13) & 15];
            w[i & 15] = t = ROL(t, 1);
            t = t + (e + 0x6ed9eba1u + ROL(a, 5) + (d ^ (b ^ c)));
            ADVANCE_STATE();
        }

        for (i = 40; i < 60; i++) {
            t = w[i & 15] ^ w[(i + 2) & 15] ^ w[(i + 8) & 15] ^ w[(i + 13) & 15];
            w[i & 15] = t = ROL(t, 1);
            t = t + (e + 0x8f1bbcdcu + ROL(a, 5) + ((b & c) | (d & (b | c))));
            ADVANCE_STATE();
        }

        for (i = 60; i < 80; i++) {
            t = w[i & 15] ^ w[(i + 2) & 15] ^ w[(i + 8) & 15] ^ w[(i + 13) & 15];
            w[i & 15] = t = ROL(t, 1);
            t = (d ^ (b ^ c)) + (e + w[i & 15] + 0xca62c1d6u + ROL(a, 5));
            ADVANCE_STATE();
        }

        ctx->state[0] += a;
        ctx->state[1] += b;
        ctx->state[2] += c;
        ctx->state[3] += d;
        ctx->state[4] += e;

        size -= 64;
        if ((int)size <= 0)
            break;
        a = ctx->state[0];
        b = ctx->state[1];
        c = ctx->state[2];
        d = ctx->state[3];
        e = ctx->state[4];
        data += 16;
    }
}
