#pragma once
/* Restore the two retail streams, including their original padding, for the
 * firmware's ordinary staging and verification path.
 * 按零售格式重建两段压缩流及填充，交给原固件暂存、校验和解压。 */
typedef struct {
    u32 weight;
    u16 left, right;
} Node;
typedef struct {
    u32 last[8192];
    u16 previous[COMPACT_CAPACITY], tokens[COMPACT_CAPACITY];
    Node nodes[4096];
    u16 heap[2049];
    u32 code[2048];
    u8 width[2048];
} StreamWork;
typedef struct {
    u8 *dst;
    u32 pos;
} Writer;

static void putbits(Writer *w, u32 value, int width)
{
    while (width--) {
        u32 i = w->pos++;
        if (i < COMPACT_CAPACITY * 8 && (value >> width & 1))
            w->dst[i >> 3] |= 128 >> (i & 7);
    }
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
    if (id < (1 << width)) {
        putbits(bits, id, width + 1);
        w->code[id] = path;
        w->width[id] = depth;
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

static u32 restoreStream(StreamWork *w, u8 *block, u32 start, const u8 *data, u32 size)
{
    if (!size || size > COMPACT_CAPACITY || start > COMPACT_CAPACITY - 16)
        return 0;
    for (int i = 0; i < 8192; i++)
        w->last[i] = 0;
    for (u32 i = 0; i < size; i++) {
        u32 offset = 2049;
        if (i + 2 < size) {
            int key = (data[i] * 251 + data[i + 1] * 17 + data[i + 2]) & 8191;
            u32 prev = w->last[key];
            if (prev && i + 1 - prev <= 2048)
                offset = i + 1 - prev;
            w->last[key] = i + 1;
        }
        w->previous[i] = offset;
    }
    int count = 0, committed = 0;
    for (u32 i = 0; i < size;) {
        int distance = 0, next;
        int n = longest(w, data, i, size, &distance);
        if (n >= 3 && !committed && longest(w, data, i + 1, size, &next) > n + 1) {
            committed = 1;
            w->tokens[count++] = data[i++];
            continue;
        }
        committed = 0;
        if (n < 3)
            w->tokens[count++] = data[i++];
        else {
            w->tokens[count++] = 256 + n - 3;
            w->tokens[count++] = 512 + distance - 1;
            i += n;
        }
    }
    Writer bits = {block, (start + 12) * 8};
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
        for (int i = 0; i < count; i++) {
            unsigned sym = w->tokens[i] - base;
            if (sym < (unsigned)limit)
                putbits(&bits, w->code[sym], w->width[sym]);
        }
        bits.pos = (bits.pos + 31) & ~31u;
        if (!stream)
            distanceStart = bits.pos / 8 - start;
    }
    if (bits.pos > COMPACT_CAPACITY * 8)
        return 0;
    u32 length = bits.pos / 8 - start;
    *(u32 *)(block + start) = 0x80000000 | (length * 4);
    Writer head = {block, (start + 4) * 8};
    putbits(&head, 0x80000000 | size, 32);
    putbits(&head, distanceStart, 32);
    return (bits.pos / 8 + 7) & ~7u;
}
