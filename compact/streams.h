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
static int longest(const u16 *prev, const u8 *start, int size, int *distance, int minLen)
{
    if (size < minLen)
        return 0;
    const u8 *end = start + (size > 258 ? 258 : size);
    int best = minLen;
    for (int back = *prev; back <= 2048; back += prev[-back]) {
        const u8 *p = start;
        if (p[best - 1] != p[best - 1 - back])
            continue;
        do {
            if (*p != p[-back])
                break;
        } while (++p != end);
        int n = p - start;
        if (n >= best) {
            best = n;
            *distance = back;
        }
    }
    return *distance ? best : 0;
}

static inline void moveWindow(u8 *dst, const u8 *src, u32 size)
{
#ifdef COMPACT_ARM9
    copyBody(dst, src, size);
#else
    __builtin_memcpy(dst, src, size);
#endif
}

static u32 restoreStream(StreamWork *w, u8 *block, u32 start, const u8 *input, u32 size)
{
    if (!size || size > sizeof(w->input) || ((size | start) & 3) || start > 0x1fff0)
        return 0;
    // Beyond the descending ITCM stack, keep the 2 KB history plus one
    // lookahead match (1 + 258, rounded to a word).
    // ITCM 栈向低地址增长。栈顶以上保留 2 KB 历史及一次向前试探所需的字节。
    enum { history = 2048, chunk = 6144, ahead = 260, span = history + chunk + ahead };
#ifdef COMPACT_ARM9
    u8 *buffer = (u8 *)0x01ff9000;
    u16 *links = (u16 *)(buffer + span);
    _Static_assert(3 * span <= 0x7000, "ITCM window too large");
#else
    u8 *buffer = (u8 *)w->input;
    u16 *links = w->previous;
#endif
    for (int i = 0; i < 4096; i++)
        w->last[i] = -2049u;
    // The low eight zero bits in the multiplier discard bytes older than
    // the current triple. All matches are still checked byte for byte.
    // 乘数低八位为零，哈希只取最近三个字节。匹配仍须逐字节确认。
    u32 window = input[0] * 256u + input[1];
    // Store distances from the other end to traverse each alphabet just once.
    // 距离从尾部倒排，按原顺序单独统计和编码。
    const int capacity = sizeof(w->tokens) / sizeof(w->tokens[0]);
    int count = 0, tail = capacity;
    u8 *data = buffer + history;
    links += history;
    int i = 0;
    for (u32 pos = 0; pos < size; pos += chunk) {
        int left = size - pos;
        int end = left < chunk ? left : chunk;
        int loaded = left < chunk + ahead ? left : chunk + ahead;
        if (pos) {
            // The last search also needed the first link of the next block.
            // 上一块的前瞻匹配已经计算了本块的第一个链接。
            moveWindow(buffer, data + chunk - history, history);
            moveWindow((u8 *)(links - history), (u8 *)(links + chunk - history), 2 * (history + 1));
            i -= chunk;
        }
        moveWindow(data, input + pos, loaded);
        int limit = left > chunk ? chunk + 1 : left - 2;
        for (int k = pos ? 1 : 0; k < limit; k++) {
            window = (window << 8) | data[k + 2];
            u32 key = (window * 0x9e377900u) >> 20;
            u32 offset = pos + k - w->last[key];
            w->last[key] = pos + k;
            links[k] = offset <= 2048 ? offset : 2049;
        }
        if (left <= chunk)
            links[left - 2] = links[left - 1] = 2049;
        while (i < end) {
            int distance = 0;
            if (links[i] > 2048) {
                w->tokens[count++] = data[i++];
                continue;
            }
            int n = longest(links + i, data + i, left - i, &distance, 3);
            // A match one byte later must be at least two bytes longer.
            // 向前试探的匹配至少要长两字节，最长只有 258 字节。
            if (n >= 3 && n < 257 && links[i + 1] <= 2048) {
                int next = 0;
                int len = longest(links + i + 1, data + i + 1, left - i - 1, &next, n + 2);
                if (len) {
                    w->tokens[count++] = data[i++];
                    distance = next;
                    n = len;
                }
            }
            if (n < 3)
                w->tokens[count++] = data[i++];
            else {
                w->tokens[count++] = 256 + n - 3;
                w->tokens[--tail] = distance - 1;
                i += n;
            }
        }
    }
    Writer bits = {block, (start + 12) * 8, 0};
    u32 distanceStart = 0;
    for (int stream = 0; stream < 2; stream++) {
        int width = stream ? 11 : 9, limit = 1 << width;
        // Walk only the current alphabet and retain the original token order.
        // 只遍历当前树的符号，按原来的出现顺序编码。
        int step = stream ? -1 : 1;
        int first = stream ? capacity - 1 : 0;
        int end = stream ? tail - 1 : count;
        for (int i = 0; i < limit; i++)
            w->nodes[i].weight = 0;
        for (int i = first; i != end; i += step)
            w->nodes[w->tokens[i]].weight++;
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
        for (int i = first; i != end; i += step) {
            unsigned sym = w->tokens[i];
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
