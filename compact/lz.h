typedef struct {
    u16 flag[2], low[2][8], mid[2][8], high[256];
} Length;
typedef struct {
    u16 match[12][2], rep[12], g0[12], g1[12], g2[12], zero[12][2];
    Length len[2];
    u16 slot[4][64], dist[128], align[16], lit[8][768];
} Model;
#include "mix.h"
typedef struct {
    u32 r, c, rate;
    const u8 *p;
    Mixer *mix;
} RC;
static inline __attribute__((always_inline)) void norm(RC *s)
{
    if (s->r < 0x1000000) {
        s->r <<= 8;
        s->c = s->c * 256 + *s->p++;
    }
}
static inline __attribute__((always_inline)) int applyCut(RC *s, u16 *p, u32 cut)
{
    if (s->c < cut) {
        s->r = cut;
        *p += (2048 - *p) >> s->rate;
        return 0;
    }
    s->r -= cut;
    s->c -= cut;
    *p -= *p >> s->rate;
    return 1;
}
#ifdef COMPACT_ARM9
_Static_assert(sizeof(literalWeights[0]) == 32 && sizeof(literalWeights[0][0]) == 16 &&
               sizeof(literalWeights[0][0][0]) == 8 && __alignof__(literalWeights) >= 4 &&
               sizeof(Counter) == 4 && __builtin_offsetof(Counter, score) == 2 &&
               __builtin_offsetof(Mixer, tables.curve) == 1024 &&
               __builtin_offsetof(Mixer, base) == 1538 && __builtin_offsetof(Mixer, weights) == 1796 &&
               __builtin_offsetof(Mixer, context) == 1800 && __builtin_offsetof(Mixer, nodes) == 1804 &&
               __builtin_offsetof(RC, r) == 0 && __builtin_offsetof(RC, c) == 4 &&
               __builtin_offsetof(RC, rate) == 8 && __builtin_offsetof(RC, p) == 12 &&
               __builtin_offsetof(RC, mix) == 16, "update ARM9 range decoder offsets");
u8 readLiteral(RC *s, u16 *lit, u32 lane, u32 prev);
#else
static inline __attribute__((always_inline)) int literalBit(RC *s, u16 *lit, u32 node, u32 lane)
{
    norm(s);
    u32 cut = mixCut(s->mix, node, lit[node], lane, s->r, s->c, -1);
    return applyCut(s, lit + node, cut);
}

// Decode a whole byte per call. A value of 256 disables the matched
// tree. After a mismatch the remaining bits use the ordinary tree.
// 每次调用解出一个字节。256 表示不使用匹配树，首次失配后改用普通树。
static __attribute__((noinline)) u8 readLiteral(RC *s, u16 *lit, u32 lane, u32 prev)
{
    u32 t = 1;
    unsigned match = prev < 256;
    while (t < 256) {
        u32 expected = (prev >> 7) & 1;
        u32 node = t + (match ? 256 + (expected << 8) : 0);
        u32 bit = literalBit(s, lit, node, lane);
        match &= (bit == expected);
        t = t * 2 + bit;
        prev <<= 1;
    }
    return (u8)t;
}
#endif

static inline __attribute__((always_inline)) int directBit(RC *s, u16 *p)
{
    norm(s);
    // Scale the 11-bit fraction first and take the high product word.
    // 先将 11 位概率移至高位，直接取 64 位乘积的高字。
    return applyCut(s, p, (u32)(((uint64_t)s->r * ((u32)*p << 21)) >> 32));
}

#ifdef COMPACT_ARM9
int tree(RC *s, u16 *p, int n, int reverse);
#else
static int tree(RC *s, u16 *p, int n, int reverse)
{
    int i = 1, t = 0;
    for (int j = 0; j < n; j++) {
        int b = directBit(s, p + i);
        i = i * 2 + b;
        t |= b << j;
    }
    return reverse ? t : i - (1 << n);
}
#endif
static int length(RC *s, Length *m, int k)
{
    if (!directBit(s, m->flag))
        return 2 + tree(s, m->low[k], 3, 0);
    if (!directBit(s, m->flag + 1))
        return 10 + tree(s, m->mid[k], 3, 0);
    return 18 + tree(s, m->high, 8, 0);
}
// The output also serves as the dictionary. / 直接用已输出的数据作为字典。
static int unpack(u8 *out, int end, const u8 *src, Model *m, Mixer *mix, int cpu)
{
    RC v = {~0u, 0, cpu ? 5u : 4u, src + 1, mix}, *s = &v;
    initMixer(mix, cpu);
    for (int j = 0; j < 4; j++)
        s->c = s->c * 256 + *s->p++;
    for (unsigned j = 0; j < sizeof(*m) / 2; j++)
        ((u16 *)m)[j] = 1024;
    int st = 0, d = 1, b = 1, c = 1, e = 1;
#ifdef COMPACT_ARM9
    // One token consumes at most 48 input bytes: two flags, ten length
    // bits, six slot bits and at most 30 distance bits. Each bit can
    // refill at most one byte. Check before starting the next token.
    // 每个符号最多含 2 位标志、10 位长度、6 位槽号和 30 位距离。每位至多
    // 补入一个字节，在首段末尾保留 64 字节，避免解码跨到未收齐的数据。
    u32 limit = cpu ? (u32)ARCHIVE + PREFIX_BYTES - 64 : ~0u;
#endif
    for (int i = 0; i < end;) {
#ifdef COMPACT_ARM9
        if ((u32)s->p >= limit) {
            if (finishRead())
                return -1;
            limit = ~0u;
        }
#endif
        int k = i & 1, n = 1;
        if (!directBit(s, &m->match[st][k])) {
            u16 *lit = m->lit[cpu ? (k << 2) + (i ? out[i - 1] >> 6 : 0) : 0];
            beginLiteral(mix, out, i, cpu);
            out[i] = readLiteral(s, lit, k, st >= 7 ? out[i - d] : 256);
            i++;
            st = st < 4 ? 0 : st < 10 ? st - 3 : st - 6;
            continue;
        }
        if (directBit(s, m->rep + st)) {
            if (!directBit(s, m->g0 + st)) {
                if (!directBit(s, &m->zero[st][k])) {
                    st = st < 7 ? 9 : 11;
                    goto copy;
                }
            } else {
                int q = b;
                if (directBit(s, m->g1 + st)) {
                    q = c;
                    if (directBit(s, m->g2 + st)) {
                        q = e;
                        e = c;
                    }
                    c = b;
                }
                b = d;
                d = q;
            }
            n = length(s, m->len + 1, k);
            st = st < 7 ? 8 : 11;
        } else {
            e = c;
            c = b;
            b = d;
            n = length(s, m->len, k);
            st = st < 7 ? 7 : 10;
            int slot = tree(s, m->slot[n < 5 ? n - 2 : 3], 6, 0);
            u32 dist = slot;
            if (slot >= 4) {
                int bits = (slot >> 1) - 1;
                dist = 2 + (slot & 1);
                if (slot < 14) {
                    dist <<= bits;
                    dist += tree(s, m->dist + dist, bits, 1);
                } else {
                    for (int j = bits; j > 4; j--) {
                        norm(s);
                        s->r >>= 1;
                        dist <<= 1;
                        if (s->c >= s->r) {
                            s->c -= s->r;
                            dist++;
                        }
                    }
                    dist = dist * 16 + tree(s, m->align, 4, 1);
                }
            }
            d = dist + 1;
        }
    copy:
        if (d <= 0 || d > i || n > end - i)
            return -1;
        while (n--) {
            out[i] = out[i - d];
            i++;
        }
    }
#ifdef COMPACT_ARM9
    // A short program must still wait for the full CRC before handoff.
    // 即使整个程序都在首段内，也必须等整包校验通过才能交接。
    if (limit != ~0u && finishRead())
        return -1;
#endif
    if (cpu)
        for (int i = 0; i + 3 < end; i += 2) {
            u8 *a = out + i;
            if ((a[1] & 248) == 240 && (a[3] & 248) == 248) {
                u32 x =
                    (((a[1] & 7) << 19) | ((a[3] & 7) << 16) | (a[2] << 8) | a[0]) - ((i + 4) >> 1);
                a[0] = x >> 11;
                a[1] = 240 | ((x >> 19) & 7);
                a[2] = x;
                a[3] = 248 | ((x >> 8) & 7);
                i += 2;
            }
        }
    return 0;
}
