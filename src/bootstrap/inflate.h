#pragma once
#include <stdint.h>

typedef struct {
    const uint8_t *next, *end;
    unsigned bits, available, failed;
} Reader;

static unsigned take(Reader *s, unsigned n)
{
    while (s->available < n) {
        if (s->next == s->end) {
            s->failed = 1;
            return 0;
        }
        s->bits |= (unsigned)*s->next++ << s->available;
        s->available += 8;
    }
    unsigned value = s->bits & ((1u << n) - 1);
    s->bits >>= n;
    s->available -= n;
    return value;
}

// Canonical DEFLATE trees. The distance and code-length alphabets share space.
// 使用规范哈夫曼码，距离表和码长表共用同一块空间。
typedef struct {
    uint16_t count[16], symbols[288];
} Tree;

static int buildTree(Tree *t, const uint8_t *length, unsigned n)
{
    unsigned offset[16], total = 0;
    int available = 1;
    for (unsigned i = 0; i < 16; i++)
        t->count[i] = 0;
    for (unsigned i = 0; i < n; i++)
        ++t->count[length[i]];
    for (unsigned i = 1; i <= 15; i++) {
        available = 2 * available - t->count[i];
        if (available < 0)
            return 0;
        offset[i] = total;
        total += t->count[i];
    }
    for (unsigned i = 0; i < n; i++)
        if (length[i])
            t->symbols[offset[length[i]]++] = i;
    return 1;
}

static unsigned symbol(Reader *s, const Tree *t)
{
    unsigned code = 0, index = 0;
    for (unsigned bits = 1; bits <= 15; bits++) {
        code = 2 * code + take(s, 1);
        if (code < t->count[bits])
            return t->symbols[index + code];
        index += t->count[bits];
        code -= t->count[bits];
    }
    s->failed = 1;
    return 0;
}

static int tables(Reader *s, unsigned type, Tree *lit, Tree *dist)
{
    static const uint8_t order[] = {16,17,18,0,8,7,9,6,10,5,11,4,12,3,13,2,14,1,15};
    uint8_t length[320];
    unsigned nl = 288, nd = 32;
    if (type == 1) {
        for (unsigned i = 0; i < 320; i++)
            length[i] = i < 144 ? 8 : i < 256 ? 9 : i < 280 ? 7 : i < 288 ? 8 : 5;
    } else if (type == 2) {
        nl = 257 + take(s, 5);
        nd = 1 + take(s, 5);
        unsigned n = 4 + take(s, 4);
        for (unsigned i = 0; i < 19; i++)
            length[order[i]] = i < n ? take(s, 3) : 0;
        if (nl > 286 || !buildTree(dist, length, 19))
            return 0;
        for (unsigned i = 0; i < nl + nd;) {
            unsigned x = symbol(s, dist), repeat = 1;
            if (s->failed || (x == 16 && !i))
                return 0;
            if (x >= 16) {
                repeat = x == 18 ? 11 + take(s, 7) : 3 + take(s, x == 16 ? 2 : 3);
                x = x == 16 ? length[i - 1] : 0;
            }
            if (repeat > nl + nd - i)
                return 0;
            while (repeat--)
                length[i++] = x;
        }
    } else {
        return 0;
    }
    return !s->failed && length[256] && buildTree(lit, length, nl)
        && buildTree(dist, length + nl, nd);
}


// In a shared window, output must never reach unread input.
// 共享暂存区时，每次写入都不得覆盖尚未读取的压缩流。
#ifdef SHARED_SCRATCH
#define CHECK_ROOM(count) do { \
    if ((uintptr_t)(out + pos + (count)) > (uintptr_t)s.next) return 0; \
} while (0)
#else
#define CHECK_ROOM(count) ((void)0)
#endif

static int expandBoot(const uint8_t *src, unsigned bytes, uint8_t *out, unsigned size)
{
    Tree lit, dist;
    Reader s = {src, src + bytes, 0, 0, 0};
    unsigned pos = 0, last;
    do {
        if (s.next == s.end && s.available < 3)
            return 0;
        last = take(&s, 1);
        unsigned type = take(&s, 2);
        if (type == 0) {
            s.bits = s.available = 0;
            if (s.end - s.next < 4)
                return 0;
            unsigned n = take(&s, 16);
            if (take(&s, 16) != (n ^ 0xffff) || n > (unsigned)(s.end - s.next) || n > size - pos)
                return 0;
            // The two cursors advance together for stored blocks.
            CHECK_ROOM(0);
            while (n--)
                out[pos++] = *s.next++;
            continue;
        }
        if (!tables(&s, type, &lit, &dist))
            return 0;
        for (;;) {
            if (s.next == s.end && !s.available)
                return 0;
            unsigned x = symbol(&s, &lit);
            if (s.failed)
                return 0;
            if (x == 256)
                break;
            if (x < 256) {
                if (pos == size)
                    return 0;
                CHECK_ROOM(1);
                out[pos++] = x;
                continue;
            }
            if (x > 285)
                return 0;
            unsigned k = x - 257;
            unsigned n = 3 + k;
            if (k == 28) {
                n = 258;
            } else if (k >= 8) {
                unsigned extra = k / 4 - 1;
                n = 3 + ((4 + (k & 3)) << extra) + take(&s, extra);
            }
            unsigned slot = symbol(&s, &dist);
            if (slot >= 30)
                return 0;
            unsigned distance = 1 + slot;
            if (slot >= 4) {
                unsigned extra = slot / 2 - 1;
                distance = 1 + ((2 + (slot & 1)) << extra) + take(&s, extra);
            }
            if (s.failed || distance > pos || n > size - pos)
                return 0;
            CHECK_ROOM(n);
            while (n--) {
                out[pos] = out[pos - distance];
                pos++;
            }
        }
    } while (!last);
    return pos == size && s.next == s.end;
}

#undef CHECK_ROOM
