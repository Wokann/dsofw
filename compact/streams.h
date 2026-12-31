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
// Beyond each block keep 2048 bytes of history and enough lookahead
// for a 258-byte match one byte ahead. Block starts stay word-aligned.
// 每块保留 2048 字节历史及延迟匹配所需的前瞻，下一块从字对齐处开始。
enum { WINDOW = 8192, LOOKAHEAD = 260, STRIDE = WINDOW - 2048 - LOOKAHEAD };
// An empty chain starts at -2049. Even that distance fits without clamping.
// 空链起点为 -2049，窗口内最大距离也能放入半字，遍历时再判断是否超过 2048。
typedef struct {
    u32 last[4096], input[WINDOW / 4];
    u16 previous[WINDOW];
} MatchWindow;
typedef struct {
    // Matching and tree construction never overlap. / 分词与建树复用同一块内存。
    union {
        MatchWindow match;
        Node nodes[4096];
    };
    u16 heap[2049];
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

static int tokenize(MatchWindow *w, StreamBuffer *buf, const u8 *input, u32 bytes)
{
    int count = 0;
    u32 pos = 0;
    for (;;) {
        u32 size = bytes < WINDOW ? bytes : WINDOW;
        u32 limit = bytes <= WINDOW ? size : size - LOOKAHEAD;
        for (u32 j = 0; j < size / 4; j++)
            w->input[j] = ((const u32 *)input)[j];
        const u8 *data = (const u8 *)w->input;
        for (int i = 0; i < 4096; i++)
            w->last[i] = -2049u;
        // The low eight zero bits in the multiplier discard bytes older than
        // the current triple. All matches are still checked byte for byte.
        // 乘数低八位为零，哈希只取最近三个字节。匹配仍须逐字节确认。
        u32 window = data[0] * 256u + data[1];
        for (u32 i = 0; i < size - 2; i++) {
            window = (window << 8) | data[i + 2];
            u32 key = (window * 0x9e377900u) >> 20;
            u32 offset = i - w->last[key];
            w->last[key] = i;
            w->previous[i] = offset;
        }
        w->previous[size - 2] = w->previous[size - 1] = 2049;
        while (pos < limit) {
            int distance = 0;
            if (w->previous[pos] > 2048) {
                buf->tokens[count++] = data[pos++];
                continue;
            }
            int n = longest(w, data, pos, size, &distance);
            // Reuse the next match when lazy parsing emits a literal. No match
            // can beat 257 by two. / 延迟匹配命中后复用结果。最长匹配只有 258 字节。
            if (n >= 3 && n < 257) {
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
                buf->tokens[count++] = 512 + distance - 1;
                pos += n;
            }
        }
        if (bytes <= WINDOW)
            return count;
        input += STRIDE;
        bytes -= STRIDE;
        // A match can cross the limit. Resume after it, keeping the full history.
        // 匹配可跨越分块边界，下一块从匹配结束处继续，保留完整历史。
        pos -= STRIDE;
    }
}

static u32 restoreStream(StreamWork *w, StreamBuffer *buf, u8 *block, u32 start, const u8 *input, u32 size)
{
    if (!size || size > COMPACT_CAPACITY || ((size | start) & 3) || start > COMPACT_CAPACITY - 16)
        return 0;
    int count = tokenize(&w->match, buf, input, size);
    Writer bits = {block, (start + 12) * 8, 0};
    u32 distanceStart = 0;
    for (int stream = 0; stream < 2; stream++) {
        int width = stream ? 11 : 9, limit = 1 << width, base = stream ? 512 : 0;
        for (int i = 0; i < limit; i++)
            w->nodes[i].weight = 0;
        for (int i = 0; i < count; i++) {
            unsigned sym = buf->tokens[i] - base;
            if (sym < (unsigned)limit)
                w->nodes[sym].weight++;
        }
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
        for (int i = 0; i < count; i++) {
            unsigned sym = buf->tokens[i] - base;
            if (sym < (unsigned)limit)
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
