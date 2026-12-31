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
               __builtin_offsetof(LiteralWeights, base) == 0 && __builtin_offsetof(LiteralWeights, previous) == 2 &&
               __builtin_offsetof(LiteralWeights, rate) == 4 && __builtin_offsetof(LiteralWeights, node) == 6 &&
               sizeof(Counter) == 4 && __builtin_offsetof(Counter, score) == 2 &&
               __builtin_offsetof(Mixer, tables.curve) == 1024 &&
               __builtin_offsetof(Mixer, base) == 1538 && __builtin_offsetof(Mixer, weights) == 1796 &&
               __builtin_offsetof(Mixer, context) == 1800 && __builtin_offsetof(Mixer, nodes) == 1804 &&
               __builtin_offsetof(RC, r) == 0 && __builtin_offsetof(RC, c) == 4 &&
               __builtin_offsetof(RC, rate) == 8 && __builtin_offsetof(RC, p) == 12 &&
               __builtin_offsetof(RC, mix) == 16, "update ARM9 range decoder offsets");
_Static_assert(PROGRAM_RATE == 5 && RESOURCE_RATE == 4 && sizeof(Model) == 14440 &&
               __builtin_offsetof(Model, match) == 0 && __builtin_offsetof(Model, rep) == 48 &&
               __builtin_offsetof(Model, g0) == 72 && __builtin_offsetof(Model, g1) == 96 &&
               __builtin_offsetof(Model, g2) == 120 && __builtin_offsetof(Model, zero) == 144 &&
               __builtin_offsetof(Model, len) == 192 && sizeof(Length) == 580 &&
               __builtin_offsetof(Model, slot) == 1352 && __builtin_offsetof(Model, dist) == 1864 &&
               __builtin_offsetof(Model, align) == 2120 && __builtin_offsetof(Model, lit) == 2152 &&
               __builtin_offsetof(Mixer, literals) == 1808 && __builtin_offsetof(Mixer, previous) == 3344,
               "update ARM9 token offsets");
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

static inline __attribute__((always_inline)) int directBit(RC *s, u16 *p)
{
    norm(s);
    // Scale the 11-bit fraction first and take the high product word.
    // 先将 11 位概率移至高位，直接取 64 位乘积的高字。
    return applyCut(s, p, (u32)(((uint64_t)s->r * ((u32)*p << 21)) >> 32));
}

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
static __attribute__((noinline)) int rareBit(RC *s, u16 *p)
{
    return directBit(s, p);
}
static int length(RC *s, Length *m, int k)
{
    if (!rareBit(s, m->flag))
        return 2 + tree(s, m->low[k], 3, 0);
    if (!rareBit(s, m->flag + 1))
        return 10 + tree(s, m->mid[k], 3, 0);
    return 18 + tree(s, m->high, 8, 0);
}

#endif

// Restore Thumb BL pairs across component boundaries in one pass.
// 将各段作为连续的半字流，一次还原 Thumb BL，包括跨段的指令对。
static inline void restoreCalls(u8 *out, int start, int end)
{
    for (int i = start; i + 3 < end; i += 2) {
        u16 *a = (u16 *)(out + i);
        u32 p = a[0], q;
        if ((p >> 11) == 30 && ((q = a[1]) >> 11) == 31) {
            u32 x = ((p & 255) | ((p & 0x700) << 11) | ((q & 2047) << 8)) - ((i + 4) >> 1);
            a[0] = 0xf000 | ((x >> 11) & 2047);
            a[1] = 0xf800 | (x & 2047);
            i += 2;
        }
    }
}

#ifdef COMPACT_ARM9
typedef struct {
    RC rc;
    u8 *next;
    u32 state, d, b, c, e;
} Pause;
#define PAUSE ((Pause *)0x020b0000)
_Static_assert(__builtin_offsetof(Pause, next) == 20 && __builtin_offsetof(Pause, e) == 40,
               "update token checkpoint offsets");

int readTokens(u8 *out, u8 *end, Pause *saved, u8 *until, u32 limit, void (*draw)(unsigned));

// The hot loop keeps the range, code and input pointer in registers across
// flags, length trees and literals. Save state only at a whole token boundary.
// 标志位、长度树和字面量共用寄存器里的区间状态，只在完整符号边界保存现场。
static __attribute__((target("thumb"), noinline))
int unpack(u8 *out, int end, const u8 *src, Model *m, Mixer *mix, int cpu, void (*draw)(unsigned))
{
    Pause *saved = PAUSE + cpu;
    u32 limit = ~0u;
    int until = end;
    if (src) {
        clearDecoder(m, (sizeof(*m) + sizeof(*mix) + 31) & ~31u);
        initMixer(mix, cpu);
        for (unsigned j = 0; j < sizeof(*m) / 2; j++)
            ((u16 *)m)[j] = 1024;
        u32 code = 0;
        for (int j = 1; j <= 4; j++)
            code = code * 256 + src[j];
        saved->rc.r = ~0u;
        saved->rc.c = code;
        saved->rc.rate = cpu ? PROGRAM_RATE : RESOURCE_RATE;
        saved->rc.p = src + 5;
        saved->next = out;
        saved->state = 0;
        saved->d = saved->b = saved->c = saved->e = 1;
        if (cpu) {
            limit = (u32)ARCHIVE + PREFIX_BYTES - 64;
            until = ARCHIVE->size[0] + ARCHIVE->size[1];
        } else {
            until = COMPACT_EARLY;
        }
    }
    saved->rc.mix = mix;
    return readTokens(out, out + end, saved, out + until, limit, draw);
}
#else
static int unpack(u8 *out, int end, const u8 *src, Model *m, Mixer *mix, int cpu)
{
    RC v = {~0u, 0, cpu ? PROGRAM_RATE : RESOURCE_RATE, src, mix}, *s = &v;
    int i = 0, st = 0, d = 1, b = 1, c = 1, e = 1;
    s->p++;
    initMixer(mix, cpu);
    for (int j = 0; j < 4; j++)
        s->c = s->c * 256 + *s->p++;
    for (unsigned j = 0; j < sizeof(*m) / 2; j++)
        ((u16 *)m)[j] = 1024;
    while (i < end) {
        int k = i & 1, n = 1;
        if (!rareBit(s, &m->match[st][k])) {
            u16 *lit = m->lit[cpu ? (k << 2) + (i ? out[i - 1] >> 6 : 0) : 0];
            beginLiteral(mix, out, i, cpu);
            out[i] = readLiteral(s, lit, k, st >= 7 ? out[i - d] : 256);
            i++;
            st = st < 4 ? 0 : st < 10 ? st - 3 : st - 6;
            continue;
        }
        if (rareBit(s, m->rep + st)) {
            if (!rareBit(s, m->g0 + st)) {
                if (!rareBit(s, &m->zero[st][k])) {
                    st = st < 7 ? 9 : 11;
                    goto copy;
                }
            } else {
                int q = b;
                if (rareBit(s, m->g1 + st)) {
                    q = c;
                    if (rareBit(s, m->g2 + st)) {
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
    if (cpu)
        restoreCalls(out, 0, end);
    return 0;
}
#endif
