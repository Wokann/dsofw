#pragma once
#ifdef __cplusplus
#include <cmath>
struct ColumnCosts { float bits[4]; };
#endif
// Three predictors share one transition table. The first uses the
// pixel position, the second spans three prior rows, the last hashes
// the current row prefix together with the preceding row.
// 三组预测共用状态表，分别使用像素位置、前三行邻域及相邻两行的组合。
enum { CONTEXTS = 3 };
// Keep each position's three weights next to its 64 local counters.
// 每个像素位置的三个权重与 64 个局部计数器连续存储。
typedef struct {
    u8 counters[64];
    u16 column;
    short weight[3];
} GlyphCell;
typedef struct {
    Tables tables;
    GlyphCell cell[132] __attribute__((aligned(4)));
    // Padded tails implement clamping without per-pixel branches.
    // 两端填充饱和值，查表时直接使用带符号的预测索引。
    u32 padded[503];  // Q16 probabilities in the high halfword. / 概率预先放在高半字。
    u8 reverse[256];
    u8 localIndex[1024];
    u8 middle[16384][16];
    u8 horizontal[1 << 18];
} Work;

// Fit a constant predictor per column, first Korean and then iQue. The three
// coefficients (local, middle, horizontal) scale the counter scores by 1/128.
// 韩版和神游分别按列拟合。开机时只更新计数器，不再逐像素调整权重。
static const u8 glyphWeights[2][11][3] = {
    {
        { 46,  45,  38},
        { 42,  49,  31},
        { 41,  44,  41},
        { 37,  50,  48},
        { 44,  45,  58},
        { 38,  42,  65},
        { 41,  47,  73},
        { 39,  40,  67},
        { 58,  38,  78},
        { 80,  50,  88},
        { 82,  49,  64},
    },
    {
        { 30,  29,  17},
        { 31,  26,  18},
        { 28,  26,  19},
        { 26,  27,  19},
        { 25,  24,  21},
        { 22,  25,  21},
        { 25,  29,  22},
        { 26,  33,  29},
        { 27,  35,  33},
        { 27,  31,  40},
        { 28,  30,  42},
    },
};

// The Korean font's sorted character map starts after the direct glyphs.
// 韩版字库先存直接索引的字形，后接按字符码排序的字形。打包时核对这段映射。
enum {
    KOREAN_MAP_FIRST = 393, KOREAN_MAP_COUNT = 2537,
    HANGUL_FIRST = 579, HANGUL_END = 2906, HANGUL_TAGS = (HANGUL_END - HANGUL_FIRST + 3) / 4,
    HANGUL_KEYS = 8 * 28, PREFIX_BITS = 11, PREFIX_LIMIT = (1 << PREFIX_BITS) - 1
};

// Syllables with their own reuse tags are kept outside the shared set.
// 具有独立复用标记的韩文音节不参与跨字库整字引用。
static inline int pendingHangul(unsigned glyph)
{
    return glyph >= HANGUL_FIRST && glyph < HANGUL_END;
}

// Group by vowel shape and final consonant. Exact pixels decide reuse.
// 按元音形状和终声分组。打包时仅在下部点阵完全相同时引用。
static inline unsigned hangulKey(unsigned syllable)
{
    // Exact divisions by 28 and 21 for syllables 0..11171, without a runtime divide.
    // 在 0..11171 内用乘法和移位分别完成除以 28 和 21。
    unsigned q = (syllable * 9363) >> 18;
    unsigned vowel = q - 21 * ((q * 3121) >> 16);
    unsigned group = (vowel >= 8 && vowel < 20) + 2 * (vowel >= 13 && vowel <= 17)
                     + 4 * ((0x9ceaa >> vowel) & 1);
    return group * 28 + (syllable - 28 * q);
}

typedef struct {
    u32 previous, older;
    unsigned end, skipBytes;
    u16 prefix[12];
} GlyphRows;

static inline unsigned glyphHistory(unsigned row)
{
    return (row << 5) | 0xffff001fu;
}

#ifdef COMPACT_ARM9
__attribute__((target("thumb")))
#endif
static unsigned tagBit(const u8 *tags, unsigned *at)
{
    unsigned n = (*at)++;
    return (tags[n >> 3] >> (7 - (n & 7))) & 1;
}

#ifdef COMPACT_ARM9
typedef struct {
    u32 l, r, code;
    u8 *stream;
    const u8 *limit;
    Work *work;
} GlyphDecoder;
_Static_assert(WARNING_NATIVE == 2930 && WARNING_END == 352 && WARNING_READY == 3282,
               "update shared warning checkpoint and verify the eight pages");
_Static_assert(CONTEXTS == 3 && sizeof(GlyphCell) == 72 &&
               __builtin_offsetof(GlyphCell, counters) == 0 &&
               __builtin_offsetof(GlyphCell, column) == 64 &&
               __builtin_offsetof(GlyphCell, weight) == 66 &&
               __builtin_offsetof(GlyphCell, weight[1]) == 68 &&
               __builtin_offsetof(Counter, next) == 0 && sizeof(Counter) == 4 &&
               __builtin_offsetof(Work, cell) == 1540 &&
               __builtin_offsetof(Work, padded[247]) == 12032 &&
               __builtin_offsetof(Work, localIndex) == 13312 &&
               __builtin_offsetof(Work, middle) == 14336 &&
               __builtin_offsetof(Work, horizontal) == 276480 &&
               __builtin_offsetof(GlyphDecoder, l) == 0 &&
               __builtin_offsetof(GlyphDecoder, r) == 4 &&
               __builtin_offsetof(GlyphDecoder, code) == 8 &&
               __builtin_offsetof(GlyphDecoder, stream) == 12 &&
               __builtin_offsetof(GlyphDecoder, limit) == 16 &&
               __builtin_offsetof(GlyphDecoder, work) == 20 &&
               __builtin_offsetof(Work, reverse) == 13056 &&
               sizeof(((Work *)0)->middle[0]) == 16, "update glyph decoder offsets");
_Static_assert(__builtin_offsetof(GlyphRows, previous) == 0 &&
               __builtin_offsetof(GlyphRows, older) == 4 &&
               __builtin_offsetof(GlyphRows, end) == 8 &&
               __builtin_offsetof(GlyphRows, skipBytes) == 12 &&
               __builtin_offsetof(GlyphRows, prefix) == 16, "update glyph row offsets");
int decodeGlyph(GlyphDecoder *s, u16 *dst, unsigned first, const GlyphRows *rows);
#endif

// Each plane stores the plan size, tag size, runs, range stream and reuse tags.
// 字库流依次存放计划长度、标记长度、分段表、区间编码数据和复用标记。
// A run holds its exclusive end and either a starting row (0/1) or
// a source glyph index plus two. The stream need not be halfword aligned.
// 每段存结束位置（不含）、首行号（0 或 1）或源字形编号加二。流不保证半字对齐。
static inline unsigned read16(const u8 *p)
{
    return p[0] | p[1] << 8;
}

#ifdef COMPACT_ARM9
__attribute__((target("thumb"), noinline))
#endif
static u32 fontcodec(u8 *buf, u8 *stream, Work *w, int enc, unsigned glyphs,
                     const u8 *native, unsigned count, unsigned bytes,
#ifdef COMPACT_ARM9
                     void (*draw)(unsigned))
#elif defined(__cplusplus)
                     const u16 *map, ColumnCosts *costs = nullptr)
#else
                     const u16 *map)
#endif
{
    u32 l = 0, r = ~0u, code = 0;
    u8 *base = stream;
    if (bytes < 12)
        return 0;
    unsigned tagBytes = read16(stream + 2);
    if (tagBytes > bytes - 12 || (!count && tagBytes != HANGUL_TAGS))
        return 0;
    bytes -= tagBytes;
    const u8 *tags = base + bytes;
    const u8 *run = stream + 4;
    unsigned plan = read16(stream);
    if (plan < 8 || plan > bytes - 4)
        return 0;
    stream += plan;
    if (!enc)
        for (int i = 0; i < 4; i++)
            code = (code << 8) | *stream++;
    initTables(&w->tables);
#ifdef COMPACT_ARM9
    // A set bit is more common in the fonts. Put its transition in the
    // low byte for direct STRB. The independent LZ tables keep their order.
    // 字库中 1 更常见，把它的下一状态放在低字节，便于直接写回。LZ 状态表不变。
    for (int i = 0; i < 256; i++) {
        u8 *next = w->tables.counter[i].next;
        u8 t = next[0];
        next[0] = next[1];
        next[1] = t;
    }
    for (int i = 0; i < 1024; i++) {
        unsigned near = (i & 3) | ((i >> 2) & 28) | ((i >> 4) & 32);
        w->localIndex[i] = __builtin_offsetof(GlyphCell, weight[1]) - near;
    }
    for (int i = 0; i <= 247; i++) {
        u16 value = sig[i < 128 ? i : 128];
        w->padded[247 - i] = (u32)value << 16;
        w->padded[247 + i] = (u32)(65536 - value) << 16;
    }
#endif
    for (int row = 0; row < 132; row += 11)
        for (int x = 0; x < 11; x++) {
            w->cell[row + x].column = x;
            for (int i = 0; i < CONTEXTS; i++)
                w->cell[row + x].weight[i] = glyphWeights[!!count][x][i];
        }
    // Reverse one row with two lookups. / 用两次查表翻转一行点阵。
    w->reverse[0] = 0;
    for (int i = 1; i < 256; i++)
        w->reverse[i] = (w->reverse[i >> 1] >> 1) | ((i & 1) << 7);
    GlyphRows rows;
#ifndef COMPACT_ARM9
    // The host checks both halves serially. / 打包器串行核对上下两部分。
    const u16 *seen[HANGUL_KEYS] = {0};
#endif
    for (int i = 0; i < 12; ++i)
        rows.prefix[i] = 2047;
    unsigned end = 0, first = 0, at = 0;
    for (unsigned g = 0; g < glyphs; g++, buf += 18) {
#ifdef COMPACT_ARM9
        if (draw)
            draw(g + count);
        // All eight warning pages can now be rendered. Also resume once
        // on the direct path, where draw is null and no page is rendered.
        // 此时八语提示都已具备字形。直接启动虽无绘制回调，也必须续解一次。
        if (g + count == WARNING_READY)
            resumeImages(draw);
#endif
        if (g == end) {
            if (run + 4 > base + plan)
                return 0;
            end = read16(run);
            first = read16(run + 2);
            run += 4;
            if (end <= g || end > glyphs)
                return 0;
        }
        // Whole-glyph references are limited to the shared non-Hangul set.
        // 整字引用限于两套字库共用的非韩文音节。
        if (first >= 2) {
            if (first - 2 >= count || pendingHangul(first - 2))
                return 0;
            if (!enc)
                for (int j = 0; j < 9; j++)
                    ((u16 *)buf)[j] = ((const u16 *)native)[9 * (first - 2) + j];
            first++;
            continue;
        }
        u16 *dst = (u16 *)buf;
#ifndef COMPACT_ARM9
        const u16 *lower = 0;
#endif
        unsigned start = first;
        rows.previous = rows.older = ~0u;
        rows.skipBytes = 0;
        rows.end = 12;
        if (!count && pendingHangul(g)) {
            unsigned i = g - HANGUL_FIRST;
            unsigned flags = (tags[i / 4] >> ((i & 3) * 2)) & 3;
#ifndef COMPACT_ARM9
            unsigned syllable = map[g - KOREAN_MAP_FIRST] - 0xac00;
            if (syllable >= 11172)
                return 0;
            unsigned key = hangulKey(syllable);
            if (flags & 2) {
                lower = seen[key];
                if (!lower)
                    return 0;
            }
            seen[key] = dst;
#endif
            if (flags & 2)
                rows.end = 7;
            if (flags & 1) {
                start = 7;
#ifdef COMPACT_ARM9
                // Seed the three preceding rows at the 77-bit split.
                // 复用前 77 位，在第 7 行起点恢复前三行的预测历史。
                for (int j = 0; j < 5; ++j)
                    dst[j] = dst[j - 9];
                dst[4] &= 8191;
                rows.previous = glyphHistory(dst[4] >> 2);
                rows.older = (glyphHistory((dst[3] >> 7) | (dst[4] << 9)) & 0x1ffffu) |
                             ((glyphHistory((dst[2] >> 12) | (dst[3] << 4)) >> 4) << 17);
#endif
            }
        }
        if (count) {
            // One presence bit, a width bit and an Elias gamma distance.
            // 神游字形先读引用标志。命中时再读列宽和 Elias gamma 回溯距离。
            if (at >= tagBytes * 8)
                return 0;
            if (tagBit(tags, &at)) {
                if (at + 2 > tagBytes * 8)
                    return 0;
                unsigned width = 3 + tagBit(tags, &at);
                unsigned zeros = 0, back = 1;
                while (at < tagBytes * 8 && !tagBit(tags, &at))
                    ++zeros;
                if (zeros >= PREFIX_BITS || at + zeros > tagBytes * 8)
                    return 0;
                while (zeros--)
                    back = 2 * back + tagBit(tags, &at);
                if (back > g)
                    return 0;
                const u16 *ref = dst - 9 * back;
                for (unsigned y = first; y < 12; ++y) {
                    unsigned i = y * 11;
                    u32 v = (ref[i >> 4] | ((u32)ref[(i >> 4) + 1] << 16)) >> (i & 15);
                    rows.prefix[y] = (2047 << width) | (w->reverse[v & 15] >> (8 - width));
                }
                rows.skipBytes = width * sizeof(GlyphCell);
            }
        }
#ifdef COMPACT_ARM9
        GlyphDecoder decoder = {l, r, code, stream, base + bytes, w};
        if (start < rows.end && !decodeGlyph(&decoder, dst, start, &rows))
            return 0;
        l = decoder.l;
        r = decoder.r;
        code = decoder.code;
        stream = decoder.stream;
        if (rows.end == 7) {
            // The decoder stops at bit 77, before the distance written by ARM7.
            // 解码停在第 77 位，尚未覆盖 ARM7 写在末尾的半字距离。
            unsigned back = dst[8];
            if (!back || back > (g - HANGUL_FIRST) * 9)
                return 0;
            const u16 *lower = dst - back;
            dst[4] = (dst[4] & 8191) | (lower[4] & ~8191);
            for (int j = 5; j < 9; ++j)
                dst[j] = lower[j];
        }
#else
        u32 a = ~0u, b = ~0u, c = ~0u;
        u32 bits = first * 2047, used = first * 11, written = 0;
        for (int y = first; y < 12; y++) {
            u32 row = rows.prefix[y];
            for (int x = rows.skipBytes / sizeof(GlyphCell); x < 11; x++) {
                unsigned j = y * 11 + x;
                if ((unsigned)y < start || (unsigned)y >= rows.end) {
                    const u16 *source = (unsigned)y < start ? dst - 9 : lower;
                    row = (row << 1) | ((source[j >> 4] >> (j & 15)) & 1);
                    continue;
                }
                u32 u = a >> x, v = b >> x;
                u32 t = c >> x;
                u32 mid = (row & 7) | (u & 248) | ((v & 240) << 4) | ((t & 96) << 7);
                // Reindex the same six neighbours. / 邻域仍取相同的六个像素。
                u32 near = (mid & 3) | ((mid >> 2) & 28) | ((mid >> 4) & 32);
                // Mix the prefix while the previous row is shifted into position.
                // 先把行前缀相乘，再加入上一行的 11 位邻域，省去拼接与旋转。
                u32 pair = row * 67127507u + (u << 21);
                // Put common all-one borders at the start of the middle table.
                // 将常见的全 1 边界放在高速工作区前部。
                u8 *slot[CONTEXTS] = {
                    &w->cell[j].counters[near],
                    &w->middle[mid ^ 16383][y],
                    &w->horizontal[pair >> 14]
                };
                const short *m = w->cell[j].weight;
                int sum = 0;
                const Counter *state[CONTEXTS];
#pragma GCC unroll 3
                for (int i = 0; i < CONTEXTS; i++) {
                    state[i] = &w->tables.counter[*slot[i]];
                    sum += state[i]->score * m[i];
                }
                // probability() divides by 2^14. Use the same signed shift by 7 as ARM9.
                // 查表函数内部右移 14 位，预乘 128 后与 ARM9 的算术右移 7 位相同。
                u32 p = probability(&w->tables, sum * 128);
                u32 cut = l + (u32)(((unsigned long long)(r - l) * p) >> 16);
                int bit = enc ? (buf[j >> 3] >> (j & 7)) & 1 : code <= cut;
#ifdef __cplusplus
                if (costs && x < 4)
                    costs[g].bits[x] += 16 - std::log2(double(bit ? p : 65536 - p));
#endif
                row = (row << 1) | bit;
                if (bit)
                    r = cut;
                else
                    l = cut + 1;
                while ((l ^ r) < 0x1000000) {
                    if (stream == base + bytes)
                        return 0;
                    if (enc)
                        *stream++ = l >> 24;
                    else {
                        code = (code << 8) | *stream++;
                    }
                    l <<= 8;
                    r = (r << 8) | 255;
                }
                int err = bit * 65536 - p;
                // Fixed weights, adaptive counters. Skip updates for errors below 1/16.
                // 固定权重，计数器仍自适应。预测误差低于 1/16 时不更新计数器。
                if (__builtin_abs(err) >= 16 * 256)
                    for (int i = 0; i < CONTEXTS; i++)
                        *slot[i] = state[i]->next[bit];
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
        if (rows.skipBytes)
            for (int j = 0; j < 12; ++j)
                rows.prefix[j] = 2047;
    }
    if (enc) {
        if (base + bytes - stream < 4)
            return 0;
        for (int i = 0; i < 4; i++) {
            *stream++ = l >> 24;
            l <<= 8;
        }
        for (unsigned i = 0; i < tagBytes; ++i)
            stream[i] = tags[i];
    }
    if (count && (at + 7) / 8 != tagBytes)
        return 0;
    return run == base + plan ? stream - base + tagBytes : 0;
}
