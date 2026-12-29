// Two four-bit counters per context. Each glyph is 11 x 12 with 12 padding bits.
// 每组上下文共用一字节，字形末尾的 12 位为零填充。
typedef struct {
    u8 count[453060];
    short feature[256];
    u8 next[2][256];
    short weight[672][16];
} Work;
#include "tables.h"
static u32 fontcodec(u8 *buf, u8 *stream, Work *w, int enc, int glyphs)
{
    u32 l = 0, r = ~0u, code = 0;
    u8 *base = stream;
    if (!enc)
        for (int i = 0; i < 4; i++)
            code = (code << 8) | *stream++;
    for (unsigned i = 0; i < 256; i++) {
        w->feature[i] = lg[i >> 4] - lg[i & 15];
        for (int k = 0; k < 2; k++) {
            int a = (i >> (k * 4)) & 15, b = (i >> (4 - k * 4)) & 15;
            if (a < 15)
                a++;
            if (b > 3)
                b = 1 + (b >> 1);
            w->next[k][i] = (a << (k * 4)) | (b << (4 - k * 4));
        }
    }
    for (int g = 0; g < glyphs; g++, buf += 18) {
        u32 a = ~0u, b = ~0u, c = ~0u, d = ~0u;
        u32 vertical[13];
        for (int i = 0; i < 13; i++)
            vertical[i] = 0;
        for (int y = 0; y < 12; y++) {
            u32 row = 2047;
            for (int x = 0; x < 11; x++) {
                unsigned j = y * 11 + x;
                u32 u = (a << 5) >> x, v = (b << 5) >> x, t = (c << 5) >> x, s = (d << 5) >> x;
                u |= 31u >> x;
                v |= 31u >> x;
                t |= 31u >> x;
                s |= 31u >> x;
                u32 Q = vertical[x + 1], L = vertical[x], R = vertical[x + 2];
                u32 z = ((u >> 4) & 7) * 2 + (row & 1);
                u32 near = z | ((v & 32) >> 1) | ((row & 2) << 4);
                u32 mid = (row & 7) | ((u & 248)) | ((v & 112) << 4);
                u32 key[16] = {near,
                               mid,
                               Q | (L << 12) | (R << 22),
                               (row & 31) | ((u & 1022) << 5) | ((v & 510) << 15),
                               row + 2048 * x,
                               near * 132 + j,
                               mid * 11 + x,
                               mid * 12 + y,
                               (row & 7) | ((u & 112) >> 1) | ((v & 112) << 2) | ((t & 112) << 5) |
                                   ((s & 112) << 8),
                               (row & 1) | ((u & 96) >> 4) | ((v & 96) >> 2) | ((t & 96)) |
                                   ((s & 96) << 2) | (x << 9),
                               (u & 1023) + (row << 10),
                               ((u & 60) >> 2) | ((v & 60) << 2) | ((t & 60) << 6) |
                                   ((s & 60) << 10),
                               (row & 15) | ((u & 480) >> 1) | ((v & 480) << 3) | ((t & 480) << 7),
                               Q | ((row & 1) << 12),
                               (row & 2047) | (x << 11) | (y << 15),
                               j};
                short *m = w->weight[j], *n = w->weight[132 + z],
                      *o = w->weight[148 + ((mid >> 1) & 511)];
                int sum = 0, F[16];
                u8 *P[16];
                P[0] = &w->count[near];
                P[1] = &w->count[mid + 64];
                P[5] = &w->count[key[5] + 2244];
                P[15] = &w->count[j + 2112];
                for (int i = 0; i < 16; i++) {
                    if (i != 0 && i != 1 && i != 5 && i != 15) {
                        u32 h = (key[i] * 257 + i) * 2654435769u;
                        u32 index = h >> (32 - 19);
                        index = 10692 + ((index * 27) >> 5);
                        P[i] = &w->count[index];
                    }
                    int f = F[i] = w->feature[*P[i]];
                    sum += f * (m[i] + n[i] + o[i]);
                }
                int ix = sum >> 16;
                u32 tprob = sig[ix < -128 || ix >= 128 ? 128 : ix < 0 ? -ix : ix];
                u32 p = ix < 0 ? tprob : 65536 - tprob;
                u32 cut = l + (u32)(((unsigned long long)(r - l) * p) >> 16);
                int bit = enc ? (buf[j >> 3] >> (j & 7)) & 1 : code <= cut;
                vertical[x + 1] = Q * 2 + bit;
                row = (row << 1) | bit;
                if (bit) {
                    r = cut;
                    if (!enc)
                        buf[j >> 3] |= 1 << (j & 7);
                } else
                    l = cut + 1;
                while ((l ^ r) < 0x1000000) {
                    if (enc)
                        *stream++ = l >> 24;
                    else
                        code = (code << 8) | *stream++;
                    l <<= 8;
                    r = (r << 8) | 255;
                }
                int err = bit * 65536 - p;
                for (int i = 0; i < 16; i++) {
                    int diff = (F[i] * err + (1 << (15 - 1))) >> 15;
                    m[i] += diff;
                    n[i] += diff;
                    o[i] += diff;
                    u8 *p = P[i];
                    *p = w->next[bit][*p];
                }
            }
            d = c;
            c = b;
            b = a;
            a = ~0u;
            for (int x = 0; x < 11; x++)
                a = (a << 1) | ((row >> x) & 1);
        }
    }
    if (enc)
        for (int i = 0; i < 4; i++) {
            *stream++ = l >> 24;
            l <<= 8;
        }
    return stream - base;
}
