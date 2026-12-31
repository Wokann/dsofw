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
// Share the less frequent flags to leave room for the two literal loops.
// 低频标志共用一个函数，为两条字面量解码循环腾出引导空间。
#ifdef COMPACT_ARM9
int rareBit(RC *s, u16 *p);
#else
static __attribute__((noinline)) int rareBit(RC *s, u16 *p)
{
    return directBit(s, p);
}
#endif
static int length(RC *s, Length *m, int k)
{
    if (!rareBit(s, m->flag))
        return 2 + tree(s, m->low[k], 3, 0);
    if (!rareBit(s, m->flag + 1))
        return 10 + tree(s, m->mid[k], 3, 0);
    return 18 + tree(s, m->high, 8, 0);
}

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
    int pos, state, d, b, c, e;
} Pause;
#define PAUSE ((Pause *)0x020b0000)
#endif

// Pause each stream on the first complete token covering the early data.
// A match may already have written some bytes of the deferred tail.
// 两条流都在覆盖启动数据的完整符号后暂停，允许匹配跨入后段。
static int unpack(u8 *out, int end, const u8 *src, Model *m, Mixer *mix, int cpu
#ifdef COMPACT_ARM9
                  , void (*draw)(unsigned)
#endif
                  )
{
    RC v = {~0u, 0, cpu ? PROGRAM_RATE : RESOURCE_RATE, src, mix}, *s = &v;
    int i = 0, st = 0, d = 1, b = 1, c = 1, e = 1;
#ifdef COMPACT_ARM9
    Pause *saved = PAUSE + cpu;
    u32 limit = ~0u;
    int until = end, frame = draw ? 0 : end;
    if (!src) {
        // Resume at a token boundary. All model pointers must use the new workspace.
        // 在符号边界继续。恢复区间和近期距离，模型指针改指向新工作区。
        *s = saved->rc;
        s->mix = mix;
        i = saved->pos;
        st = saved->state;
        d = saved->d;
        b = saved->b;
        c = saved->c;
        e = saved->e;
        goto decode;
    }
    if (cpu) {
        limit = (u32)ARCHIVE + PREFIX_BYTES - 64;
        until = ARCHIVE->size[0] + ARCHIVE->size[1];
    } else {
        until = COMPACT_EARLY;
    }
#else
    int until = end;
#endif
    s->p++;
#ifdef COMPACT_ARM9
    // Start the burst on the model boundary. No block straddles two TCM banks.
    // 从模型起点整块清零，单次传输不会跨过两种紧耦合存储器的边界。
    clearDecoder(m, (sizeof(*m) + sizeof(*mix) + 31) & ~31u);
#endif
    initMixer(mix, cpu);
    for (int j = 0; j < 4; j++)
        s->c = s->c * 256 + *s->p++;
    for (unsigned j = 0; j < sizeof(*m) / 2; j++)
        ((u16 *)m)[j] = 1024;
#ifdef COMPACT_ARM9
decode:
#endif
    while (i < until) {
#ifdef COMPACT_ARM9
        // Leave room for the longest refill before consuming the unchecked tail.
        // 预留最长符号的补读空间，使用后段前先等整包校验。
        if ((u32)s->p >= limit) {
            if (finishRead())
                return -1;
            limit = ~0u;
        }
        if (i >= frame) {
            frame = i + 512;
            draw(0);
        }
#endif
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
#ifdef COMPACT_ARM9
    if (limit != ~0u && finishRead())
        return -1;
    if (until != end) {
        saved->rc = *s;
        saved->pos = i;
        saved->state = st;
        saved->d = d;
        saved->b = b;
        saved->c = c;
        saved->e = e;
    }
#else
    if (cpu)
        restoreCalls(out, 0, end);
#endif
    return 0;
}
