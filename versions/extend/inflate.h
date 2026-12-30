#pragma once
#include <stdint.h>

// Raw DEFLATE with Z_FIXED. zlib may also store incompressible blocks.
// 只接受固定码表和原样存储的 DEFLATE 块。输入输出长度均由一级引导指定。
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

// Fixed Huffman codes are transmitted most significant bit first.
// 固定哈夫曼码按最高位在前读取，附加位仍按最低位在前读取。
static unsigned code(Reader *s, unsigned n)
{
    unsigned bits = take(s, n), value = 0;
    while (n--) {
        value = 2 * value + (bits & 1);
        bits >>= 1;
    }
    return value;
}

static unsigned symbol(Reader *s)
{
    unsigned x = code(s, 7);
    if (x < 24)
        return 256 + x;
    x = 2 * x + take(s, 1);
    if (x < 192)
        return x - 48;
    if (x < 200)
        return 280 + (x - 192);
    return 144 + 2 * (x - 200) + take(s, 1);
}

static int expandBoot(const uint8_t *src, unsigned bytes, uint8_t *out, unsigned size)
{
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
            while (n--)
                out[pos++] = *s.next++;
            continue;
        }
        if (type != 1)
            return 0;
        for (;;) {
            if (s.next == s.end && s.available < 7)
                return 0;
            unsigned x = symbol(&s);
            if (s.failed)
                return 0;
            if (x == 256)
                break;
            if (x < 256) {
                if (pos == size)
                    return 0;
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
            unsigned slot = code(&s, 5);
            if (slot >= 30)
                return 0;
            unsigned distance = 1 + slot;
            if (slot >= 4) {
                unsigned extra = slot / 2 - 1;
                distance = 1 + ((2 + (slot & 1)) << extra) + take(&s, extra);
            }
            if (s.failed || distance > pos || n > size - pos)
                return 0;
            while (n--) {
                out[pos] = out[pos - distance];
                pos++;
            }
        }
    } while (!last);
    return pos == size && s.next == s.end;
}
