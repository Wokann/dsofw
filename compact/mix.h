#pragma once
#include "tables.h"

#ifdef COMPACT_ARM9
void clearDecoder(void *dst, u32 bytes);
#else
static inline void clearDecoder(void *dst, u32 bytes)
{
    for (u32 i = 0; i < bytes / 4; i++)
        ((u32 *)dst)[i] = 0;
}
#endif

// One lookup yields the signed feature and the next counter for either bit.
// 一次查表同时获得带符号的特征值和两种输入对应的新计数。
typedef struct {
    u8 next[2];
    short score;
} Counter;

typedef struct {
    Counter counter[256];
    u16 curve[257];
} Tables;

#ifdef COMPACT_ARM9
__attribute__((target("thumb")))
#endif
static void initTables(Tables *t)
{
    // Expand both halves once for direct indexing in the inner loops.
    // 初始化时补齐曲线两侧，解码时直接按带符号的分数查表。
    for (int i = 0; i < 129; i++) {
        t->curve[128 - i] = sig[i];
        t->curve[128 + i] = 65536 - sig[i];
    }
    // Each nibble counts one bit value. Reinforce the observed bit and
    // reduce the opposite count without forgetting that it has occurred.
    // 两个半字节分别记录 0 和 1。增加命中计数，衰减另一项并保留出现记录。
    for (unsigned i = 0; i < 256; i++) {
        unsigned ones = i >> 4, zeros = i & 15;
        unsigned lessOnes = ones ? 1 + ones / 2 : 0;
        unsigned lessZeros = zeros ? 1 + zeros / 2 : 0;
        t->counter[i].score = lg[ones] - lg[zeros];
        t->counter[i].next[0] = (lessOnes << 4) | (zeros < 15 ? zeros + 1 : 15);
        t->counter[i].next[1] = ((ones < 15 ? ones + 1 : 15) << 4) | lessZeros;
    }
}

static inline u32 probability(const Tables *t, int sum)
{
    int ix = sum >> 14;
    return t->curve[ix < -128 ? 0 : ix > 128 ? 256 : ix + 128];
}

// ARM9 uses the low byte of the second word for the variable shift and
// its upper halfword for the node coefficient, all in one register.
// ARM9 用第二个字的低字节控制移位，高半字保存节点系数，两者共用一个寄存器。
enum { RESOURCE_RATE = 4, PROGRAM_RATE = 5 };
typedef struct {
    short base, previous, rate, node;
} LiteralWeights;

// Only literal bits use the mixer. Separate the byte lanes so that
// a Thumb byte sees the preceding byte at the same halfword offset.
// 只对字面量混合预测。按奇偶地址分表，指令字节参考上个半字的对应位置。
typedef struct {
    Tables tables;
    short base[128];
    // One group per byte lane and match state. / 按字节位置和匹配状态分组。
    const LiteralWeights (*weights)[2];
    u8 *context, *nodes;
    u8 literals[2][768];
    // Store the root levels together for both lanes. / 两个通道的浅层节点连续存放。
    u8 previous[256 * 512];
} Mixer;

// Literal coefficients fitted offline to the two streams. Indices select
// resource/program, byte parity and ordinary/matched tree.
// 用程序和资源的字面量统计离线拟合，按流、字节奇偶、普通或匹配树选取。
static const LiteralWeights literalWeights[2][2][2] __attribute__((aligned(4))) = {
    {
        {{2802, 1837, RESOURCE_RATE, 1144}, {3222, 1846, RESOURCE_RATE, 2160}},
        {{2442, 2664, RESOURCE_RATE, 2549}, {3288, 2595, RESOURCE_RATE, 1785}},
    },
    {
        {{3779,  749, PROGRAM_RATE, 1516}, {3437,  877, PROGRAM_RATE, 2881}},
        {{2761, 3771, PROGRAM_RATE, 1950}, {2858, 2764, PROGRAM_RATE, 5105}},
    },
};

static void initMixer(Mixer *m, int cpu)
{
#ifndef COMPACT_ARM9
    clearDecoder(m, sizeof(*m));
#endif
    initTables(&m->tables);
    // Log odds are antisymmetric. / 对数赔率关于表中心反对称。
    for (int i = 0; i < 64; i++) {
        m->base[i] = odds[i];
        m->base[127 - i] = -odds[i];
    }
    m->weights = literalWeights[cpu];
}

static inline void beginLiteral(Mixer *m, const u8 *data, u32 i, int cpu)
{
    // Resources use the upper six bits of the preceding byte.
    // 资源流以前一字节的高六位作为上下文。
    unsigned back = cpu ? 2 : 1;
    u32 x = i >= back ? data[i - back] : 0;
    m->nodes = m->literals[i & 1];
    m->context = m->previous + 2 * (cpu ? x : x >> 2) + (i & 1);
}

// The two matched-literal branches share weights but keep separate counters.
// 匹配字面量的两棵树共享权重，分别保留各自的计数。
static inline u32 literalPrediction(const Mixer *m, unsigned node, u16 p, u32 lane)
{
    const LiteralWeights *w = &m->weights[lane][node >= 256];
    int sum = w->base * m->base[p >> 4];
    sum += w->previous * m->tables.counter[m->context[(node & 255) * 512]].score;
    sum += w->node * m->tables.counter[m->nodes[node]].score;
    return probability(&m->tables, sum);
}

static inline void observeLiteral(Mixer *m, unsigned node, int bit)
{
    u8 *ctx = m->context + (node & 255) * 512;
    *ctx = m->tables.counter[*ctx].next[bit];
    m->nodes[node] = m->tables.counter[m->nodes[node]].next[bit];
}

static inline u32 mixCut(Mixer *m, unsigned node, u16 p, u32 lane,
                         u32 range, u32 code, int bit)
{
    u32 prediction = literalPrediction(m, node, p, lane);
    u32 cut = (u32)(((uint64_t)range * (65536 - prediction)) >> 16);
    observeLiteral(m, node, bit < 0 ? code >= cut : bit);
    return cut;
}
