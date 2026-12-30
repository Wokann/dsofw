#pragma once
// Three predictors share one transition table. The first uses the
// pixel position, the second spans three prior rows, the last hashes
// the current row prefix together with the preceding row.
// 三组预测共用状态表，分别使用像素位置、前三行邻域及相邻两行的组合。
enum { CONTEXTS = 3 };
// Keep each position's three weights next to its 64 local counters.
// 每个像素位置的三个权重与 64 个局部计数器连续存储。
typedef struct {
    u8 counters[64];
    short weight[3];
    short padding;
} GlyphCell;
typedef struct {
    Tables tables;
    GlyphCell cell[132] __attribute__((aligned(4)));
    u8 reverse[256];
    // Padded tails implement clamping without per-pixel branches.
    // 两端填充饱和值，查表时直接使用带符号的预测索引。
    u16 padded[1502];
    u8 middle[16384][16];
    u8 horizontal[1 << 18];
} Work;

#ifdef COMPACT_ARM9
typedef struct {
    u32 l, r, code;
    u8 *stream;
    const u8 *limit;
    Work *work;
} GlyphDecoder;
_Static_assert(CONTEXTS == 3 && sizeof(GlyphCell) == 72 &&
               __builtin_offsetof(GlyphCell, counters) == 0 &&
               __builtin_offsetof(GlyphCell, weight) == 64 &&
               __builtin_offsetof(Work, cell) == 1540 &&
               __builtin_offsetof(Work, padded[750]) == 12800 &&
               __builtin_offsetof(Work, middle) == 14304 &&
               __builtin_offsetof(Work, horizontal) == 276448 &&
               __builtin_offsetof(GlyphDecoder, l) == 0 &&
               __builtin_offsetof(GlyphDecoder, r) == 4 &&
               __builtin_offsetof(GlyphDecoder, code) == 8 &&
               __builtin_offsetof(GlyphDecoder, stream) == 12 &&
               __builtin_offsetof(GlyphDecoder, limit) == 16 &&
               __builtin_offsetof(GlyphDecoder, work) == 20 &&
               __builtin_offsetof(Work, reverse) == 11044 &&
               sizeof(((Work *)0)->middle[0]) == 16, "update glyph decoder offsets");
int decodeGlyph(GlyphDecoder *s, u16 *dst, unsigned first);
#endif

// A run holds its exclusive end and either a starting row (0/1) or
// a source glyph index plus two. The stream need not be halfword aligned.
// 每段存结束位置（不含）、首行号（0 或 1）或源字形编号加二。流不保证半字对齐。
static inline unsigned read16(const u8 *p)
{
    return p[0] | p[1] << 8;
}

static u32 fontcodec(u8 *buf, u8 *stream, Work *w, int enc, unsigned glyphs,
                     const u8 *native, unsigned count, unsigned bytes)
{
    u32 l = 0, r = ~0u, code = 0;
    u8 *base = stream;
    if (bytes < 10)
        return 0;
    const u8 *run = stream + 2;
    unsigned plan = read16(stream);
    if (plan > bytes - 4)
        return 0;
    stream += plan;
    if (!enc)
        for (int i = 0; i < 4; i++)
            code = (code << 8) | *stream++;
    initTables(&w->tables);
#ifdef COMPACT_ARM9
    for (int i = 0; i <= 750; i++) {
        u16 value = sig[i < 128 ? i : 128];
        w->padded[750 - i] = value;
        w->padded[750 + i] = 65536 - value;
    }
#endif
    // The second plane references the first and starts at a lower weight.
    // 第二套字库引用第一套，使用较低的初始权重。
    for (int j = 0; j < 132; j++)
        for (int i = 0; i < CONTEXTS; i++)
            w->cell[j].weight[i] = count ? 4096 : 8192;
    // Reverse one row with two lookups. / 用两次查表翻转一行点阵。
    w->reverse[0] = 0;
    for (int i = 1; i < 256; i++)
        w->reverse[i] = (w->reverse[i >> 1] >> 1) | ((i & 1) << 7);
    unsigned end = 0, first = 0;
    for (unsigned g = 0; g < glyphs; g++, buf += 18) {
        if (g == end) {
            if (run + 4 > base + plan)
                return 0;
            end = read16(run);
            first = read16(run + 2);
            run += 4;
            if (end <= g || end > glyphs)
                return 0;
        }
        if (first >= 2) {
            if (first - 2 >= count)
                return 0;
            if (!enc)
                for (int j = 0; j < 9; j++)
                    ((u16 *)buf)[j] = ((const u16 *)native)[9 * (first - 2) + j];
            first++;
            continue;
        }
#ifdef COMPACT_ARM9
        GlyphDecoder decoder = {l, r, code, stream, base + bytes, w};
        if (!decodeGlyph(&decoder, (u16 *)buf, first))
            return 0;
        l = decoder.l;
        r = decoder.r;
        code = decoder.code;
        stream = decoder.stream;
#else
        u32 a = ~0u, b = ~0u, c = ~0u;
        u32 bits = first * 2047, used = first * 11, written = 0;
        for (int y = first; y < 12; y++) {
            u32 row = 2047;
            for (int x = 0; x < 11; x++) {
                unsigned j = y * 11 + x;
                u32 u = a >> x, v = b >> x;
                u32 t = c >> x;
                u32 mid = (row & 7) | (u & 248) | ((v & 112) << 4) | ((t & 112) << 7);
                // Reindex the same six neighbours. / 邻域仍取相同的六个像素。
                u32 near = (mid & 3) | ((mid >> 2) & 28) | ((mid >> 4) & 32);
                u32 pair = (u & 1023) + (row << 10);
                // Put common all-one borders at the start of the middle table.
                // 将常见的全 1 边界放在高速工作区前部。
                u8 *slot[CONTEXTS] = {
                    &w->cell[j].counters[near],
                    &w->middle[mid ^ 16383][y],
                    &w->horizontal[(pair * 2654435769u) >> 14]
                };
                short *m = w->cell[j].weight;
                int sum = 0;
                const Counter *state[CONTEXTS];
#pragma GCC unroll 3
                for (int i = 0; i < CONTEXTS; i++) {
                    state[i] = &w->tables.counter[*slot[i]];
                    sum += state[i]->score * m[i];
                }
                u32 p = probability(&w->tables, sum);
                u32 cut = l + (u32)(((unsigned long long)(r - l) * p) >> 16);
                int bit = enc ? (buf[j >> 3] >> (j & 7)) & 1 : code <= cut;
                row = (row << 1) | bit;
                if (bit)
                    r = cut;
                else
                    l = cut + 1;
                while ((l ^ r) < 0x1000000) {
                    if (enc)
                        *stream++ = l >> 24;
                    else {
                        if (stream == base + bytes)
                            return 0;
                        code = (code << 8) | *stream++;
                    }
                    l <<= 8;
                    r = (r << 8) | 255;
                }
                int err = bit * 65536 - p;
                // Skip training below 12/256 error. Both sides still code every pixel.
                // 预测误差低于 12/256 时跳过训练。每个像素仍正常编解码。
                if (__builtin_abs(err) >= 12 * 256) {
#pragma GCC unroll 3
                    for (int i = 0; i < CONTEXTS; i++) {
                        int diff = (state[i]->score * err + 16384) >> 15;
                        m[i] += diff;
                        *slot[i] = state[i]->next[bit];
                    }
                }
            }
            c = b;
            b = a;
            // Reverse the 11 pixels and restore the leading one bits.
            // 反转本行 11 个像素，补回高位的 1。
            a = ~2047u | (w->reverse[row & 255] << 3) | (w->reverse[(row >> 8) & 7] >> 5);
            // Flush each decoded row in halfwords without reading main RAM.
            // 利用已经反转的行数据，按半字输出，避免反复读取主存。
            if (!enc) {
                bits |= (a & 2047) << used;
                used += 11;
                if (used >= 16) {
                    ((u16 *)buf)[written++] = bits;
                    bits >>= 16;
                    used -= 16;
                }
            }
            // Add the left border once per row. / 每行只补一次左边界。
            a = (a << 5) | 31;
        }
        // Four final pixels and twelve zero padding bits. / 末尾四个像素及十二位补零。
        if (!enc)
            ((u16 *)buf)[8] = bits;
#endif
    }
    if (enc)
        for (int i = 0; i < 4; i++) {
            *stream++ = l >> 24;
            l <<= 8;
        }
    return run == base + plan ? stream - base : 0;
}
