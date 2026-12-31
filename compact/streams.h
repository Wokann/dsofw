#pragma once
/* Restore the two retail streams, including their original padding, for the
 * firmware's ordinary staging and verification path.
 * 按零售格式重建两段压缩流及填充，交给原固件暂存、校验和解压。 */
// A leaf needs its code only after tree construction is complete.
// 叶子节点在建树完成后才用编码覆盖权重。
typedef struct {
    union { u32 weight, code; };
    union { u16 left, width; };
    u16 right;
} Node;
// Build a single chain for the whole component, reusing the old boot-pair copy.
// 一次为整个组件建链，复用已不用的双核程序副本。
enum { CHAIN_BITS = 13, CHAIN_COUNT = 1 << CHAIN_BITS, NO_MATCH = 2049 };
typedef struct {
    u32 last[CHAIN_COUNT];
    u16 previous[COMPACT_CAPACITY];
} MatchWindow;
typedef union {
    MatchWindow match;
    struct {
        Node nodes[4096];
        u16 heap[2049];
    };
} StreamWork;
typedef struct {
    u16 tokens[COMPACT_CAPACITY];
} StreamBuffer;
typedef struct {
    u8 *dst;
    u32 pos, bits;
} Writer;

// Keep the last 32 bits in a register and emit each complete word only once.
// 暂存最近 32 位，凑齐一个字后只写入一次。
static inline void putbits(Writer *w, u32 value, unsigned width)
{
    u32 pos = w->pos, used = pos & 31;
    if (used + width >= 32 && pos < COMPACT_CAPACITY * 8) {
        u32 word = (w->bits << (32 - used)) | (value >> (used + width - 32));
        ((u32 *)w->dst)[pos >> 5] = __builtin_bswap32(word);
    }
    w->bits = (w->bits << width) | value;
    w->pos = pos + width;
}

static void sink(StreamWork *w, int count, int i)
{
    u16 a = w->heap[i];
    while (2 * i <= count) {
        int c = i * 2;
        if (c < count && w->nodes[w->heap[c + 1]].weight < w->nodes[w->heap[c]].weight)
            c++;
        if (w->nodes[a].weight <= w->nodes[w->heap[c]].weight)
            break;
        w->heap[i] = w->heap[c];
        i = c;
    }
    w->heap[i] = a;
}

static void paths(StreamWork *w, Writer *bits, int id, int width, u32 path, int depth)
{
    if (depth >= 32) {
        bits->pos = COMPACT_CAPACITY * 8 + 1;
        return;
    }
    if (id < (1 << width)) {
        putbits(bits, id, width + 1);
        w->nodes[id].code = path;
        w->nodes[id].width = depth;
    } else {
        putbits(bits, 1, 1);
        paths(w, bits, w->nodes[id].left, width, path * 2, depth + 1);
        paths(w, bits, w->nodes[id].right, width, path * 2 + 1, depth + 1);
    }
}

/* The retail encoder resolves ties in favor of the oldest match.
 * 长度相同时选择窗口中距离最远的匹配。 */
static int longest(MatchWindow *w, const u8 *data, int pos, int size, int *distance)
{
    const u8 *start = data + pos;
    const u8 *end = data + size;
    const u16 *previous = w->previous + pos;
    if (end - start > 258)
        end = start + 258;
    int best = 2;
    for (int back = *previous; back <= 2048; back += previous[-back]) {
        // The last two positions have no chain. / 最后两个位置的链均为空。
        const u8 *p = start;
        do {
            if (*p != p[-back])
                break;
        } while (++p != end);
        int n = p - start;
        if (n >= best && n >= 3) {
            best = n;
            *distance = back;
        }
    }
    return best;
}

// Literal/length codes grow forward and distances grow backward. Each
// match uses two slots for at least three input bytes, so the runs fit.
// 字面量和长度从前往后写，距离从后往前写。每个匹配至少占三字节，只用两个符号位。
static int tokenize(MatchWindow *w, StreamBuffer *buf, const u8 *data, u32 size, int *split)
{
    int count = 0;
    int tail = COMPACT_CAPACITY;
    u32 pos = 0;
    for (int i = 0; i < CHAIN_COUNT; i++)
        w->last[i] = -NO_MATCH;
    // Only the last three bytes affect the key. Saturate before narrowing
    // the distance, even when the component is larger than 64 KiB.
    // 哈希只取末三个字节。组件可超过 64 KiB，必须先截断距离再写半字。
    u32 window = data[0] * 256u + data[1];
    for (u32 i = 0; i < size - 2; i++) {
        window = (window << 8) | data[i + 2];
        u32 key = (window * 0x9e377900u) >> (32 - CHAIN_BITS);
        u32 offset = i - w->last[key];
        w->last[key] = i;
        w->previous[i] = offset < NO_MATCH ? offset : NO_MATCH;
    }
    w->previous[size - 2] = w->previous[size - 1] = NO_MATCH;
    while (pos < size) {
        int distance = 0;
        if (w->previous[pos] >= NO_MATCH) {
            buf->tokens[count++] = data[pos++];
            continue;
        }
        int n = longest(w, data, pos, size, &distance);
        // Reuse the next match when lazy parsing emits a literal. No match
        // can beat 257 by two. / 延迟匹配命中后复用结果。最长匹配只有 258 字节。
        if (n >= 3 && n < 257 && w->previous[pos + 1] < NO_MATCH) {
            int next = 0;
            int len = longest(w, data, pos + 1, size, &next);
            if (len > n + 1) {
                buf->tokens[count++] = data[pos++];
                distance = next;
                n = len;
            }
        }
        if (n < 3)
            buf->tokens[count++] = data[pos++];
        else {
            buf->tokens[count++] = 256 + n - 3;
            buf->tokens[--tail] = distance - 1;
            pos += n;
        }
    }
    *split = tail;
    return count;
}

static u32 restoreStream(StreamWork *w, StreamBuffer *buf, u8 *block, u32 start, const u8 *input, u32 size)
{
    if (!size || size > COMPACT_CAPACITY || ((size | start) & 3) || start > COMPACT_CAPACITY - 16)
        return 0;
    int split;
    int count = tokenize(&w->match, buf, input, size, &split);
    Writer bits = {block, (start + 12) * 8, 0};
    u32 distanceStart = 0;
    for (int stream = 0; stream < 2; stream++) {
        int width = stream ? 11 : 9, limit = 1 << width;
        // Walk only the current alphabet and retain the original token order.
        // 只遍历当前树的符号，按原来的出现顺序编码。
        int step = stream ? -1 : 1;
        int first = stream ? COMPACT_CAPACITY - 1 : 0;
        int end = stream ? split - 1 : count;
        for (int i = 0; i < limit; i++)
            w->nodes[i].weight = 0;
        for (int i = first; i != end; i += step)
            w->nodes[buf->tokens[i]].weight++;
        int n = 0;
        for (int i = 0; i < limit; i++)
            if (w->nodes[i].weight)
                w->heap[++n] = i;
        if (n < 2)
            return 0;
        for (int i = n / 2; i; i--)
            sink(w, n, i);
        int parent = limit;
        while (n > 1) {
            int a = w->heap[1];
            w->heap[1] = w->heap[n--];
            sink(w, n, 1);
            int b = w->heap[1];
            w->nodes[parent].left = a;
            w->nodes[parent].right = b;
            w->nodes[parent].weight = w->nodes[a].weight + w->nodes[b].weight;
            w->heap[1] = parent++;
            sink(w, n, 1);
        }
        paths(w, &bits, w->heap[1], width, 0, 0);
        if (bits.pos > COMPACT_CAPACITY * 8)
            return 0;
        for (int i = first; i != end; i += step) {
            unsigned sym = buf->tokens[i];
            putbits(&bits, w->nodes[sym].code, w->nodes[sym].width);
        }
        putbits(&bits, 0, (0u - bits.pos) & 31);
        if (!stream)
            distanceStart = bits.pos / 8 - start;
    }
    if (bits.pos > COMPACT_CAPACITY * 8)
        return 0;
    u32 length = bits.pos / 8 - start;
    *(u32 *)(block + start) = 0x80000000 | (length * 4);
    *(u32 *)(block + start + 4) = __builtin_bswap32(0x80000000 | size);
    *(u32 *)(block + start + 8) = __builtin_bswap32(distanceStart);
    return (bits.pos / 8 + 7) & ~7u;
}
