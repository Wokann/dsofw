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
typedef struct {
    // Reuse DTCM after tokenization. / 分词结束后，哈夫曼节点复用哈希表的 DTCM。
    union {
        u32 last[4096];
        Node nodes[4096];
    };
    u32 input[0x18000 / 4];
    u16 previous[0x18000], tokens[0x18000];
    u16 heap[2049];
} StreamWork;
typedef struct {
    u8 *dst;
    u32 pos, bits;
} Writer;

// Keep the last 32 bits in a register and emit each complete word only once.
// 暂存最近 32 位，凑齐一个字后只写入一次。
#ifdef COMPACT_ARM9
__attribute__((always_inline))
#endif
static inline void putbits(Writer *w, u32 value, unsigned width)
{
    u32 pos = w->pos, used = pos & 31;
    if (used + width >= 32 && pos < 0x20000 * 8) {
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
        bits->pos = 0x20000 * 8 + 1;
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
static int longest(StreamWork *w, const u8 *data, int pos, int size, int *distance)
{
    int best = 2, end = size - pos;
    if (end > 258)
        end = 258;
    for (int back = w->previous[pos]; back <= 2048; back += w->previous[pos - back]) {
        int n = 0;
        while (n < end && data[pos + n] == data[pos - back + n])
            n++;
        if (n >= best && n >= 3) {
            best = n;
            *distance = back;
        }
    }
    return best;
}

static u32 restoreStream(StreamWork *w, u8 *block, u32 start, const u8 *input, u32 size)
{
    if (!size || size > sizeof(w->input) || ((size | start) & 3) || start > 0x1fff0)
        return 0;
    // The source is uncached on ARM9. Keep the match window in cached scratch.
    // 原数据所在区域不使用数据缓存。先复制到工作区，再反复查找匹配。
    for (u32 i = 0; i < size / 4; i++)
        w->input[i] = ((const u32 *)input)[i];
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
        w->previous[i] = offset <= 2048 ? offset : 2049;
    }
    w->previous[size - 2] = w->previous[size - 1] = 2049;
    int count = 0;
    for (u32 i = 0; i < size;) {
        int distance = 0;
        if (w->previous[i] > 2048) {
            w->tokens[count++] = data[i++];
            continue;
        }
        int n = longest(w, data, i, size, &distance);
        // Reuse the next match when lazy parsing emits a literal. No match
        // can beat 257 by two. / 延迟匹配命中后复用结果。最长匹配只有 258 字节。
        if (n >= 3 && n < 257) {
            int next = 0;
            int len = longest(w, data, i + 1, size, &next);
            if (len > n + 1) {
                w->tokens[count++] = data[i++];
                distance = next;
                n = len;
            }
        }
        if (n < 3)
            w->tokens[count++] = data[i++];
        else {
            w->tokens[count++] = 256 + n - 3;
            w->tokens[count++] = 512 + distance - 1;
            i += n;
        }
    }
    Writer bits = {block, (start + 12) * 8, 0};
    u32 distanceStart = 0;
    for (int stream = 0; stream < 2; stream++) {
        int width = stream ? 11 : 9, limit = 1 << width, base = stream ? 512 : 0;
        for (int i = 0; i < limit; i++)
            w->nodes[i].weight = 0;
        for (int i = 0; i < count; i++) {
            unsigned sym = w->tokens[i] - base;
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
        if (bits.pos > 0x20000 * 8)
            return 0;
        for (int i = 0; i < count; i++) {
            unsigned sym = w->tokens[i] - base;
            if (sym < (unsigned)limit)
                putbits(&bits, w->nodes[sym].code, w->nodes[sym].width);
        }
        putbits(&bits, 0, (0u - bits.pos) & 31);
        if (!stream)
            distanceStart = bits.pos / 8 - start;
    }
    if (bits.pos > 0x20000 * 8)
        return 0;
    u32 length = bits.pos / 8 - start;
    *(u32 *)(block + start) = 0x80000000 | (length * 4);
    *(u32 *)(block + start + 4) = __builtin_bswap32(0x80000000 | size);
    *(u32 *)(block + start + 8) = __builtin_bswap32(distanceStart);
    return (bits.pos / 8 + 7) & ~7u;
}
