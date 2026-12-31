typedef struct {
    u32 r, c, rate;
    const u8 *p;
} RC;
typedef struct {
    u16 flag[2], low[2][8], mid[2][8], high[256];
} Length;
typedef struct {
    u16 match[12][2], rep[12], g0[12], g1[12], g2[12], zero[12][2];
    Length len[2];
    u16 slot[4][64], dist[128], align[16], lit[8][768];
} Model;
static void norm(RC *s)
{
    if (s->r < 0x1000000) {
        s->r <<= 8;
        s->c = s->c * 256 + *s->p++;
    }
}
static inline __attribute__((always_inline)) int get(RC *s, u16 *p)
{
    norm(s);
    u32 cut = (s->r >> 11) * *p;
    if (s->c < cut) {
        s->r = cut;
        *p += (2048 - *p) >> s->rate;
        return 0;
    }
    s->r -= cut;
    s->c -= cut;
    *p -= *p >> s->rate;
    return 1;
}
#ifdef COMPACT_ARM9
_Static_assert(sizeof(RC) == 16 && __builtin_offsetof(RC, r) == 0 &&
               __builtin_offsetof(RC, c) == 4 && __builtin_offsetof(RC, rate) == 8 &&
               __builtin_offsetof(RC, p) == 12, "update ARM9 range decoder offsets");
int tree(RC *s, u16 *p, int n, int reverse);
u8 readLiteral(RC *s, u16 *lit, unsigned match);
#else
static int tree(RC *s, u16 *p, int n, int reverse)
{
    int i = 1, t = 0;
    for (int j = 0; j < n; j++) {
        int b = get(s, p + i);
        i = i * 2 + b;
        t |= b << j;
    }
    return reverse ? t : i - (1 << n);
}
#endif
static int length(RC *s, Length *m, int k)
{
    if (!get(s, m->flag))
        return 2 + tree(s, m->low[k], 3, 0);
    if (!get(s, m->flag + 1))
        return 10 + tree(s, m->mid[k], 3, 0);
    return 18 + tree(s, m->high, 8, 0);
}
// The output also serves as the dictionary. / 直接用已输出的数据作为字典。
static int unpack(u8 *out, int end, const u8 *src, Model *m, int cpu)
{
    RC v = {~0u, 0, cpu ? 5u : 4u, src + 1}, *s = &v;
    for (int j = 0; j < 4; j++)
        s->c = s->c * 256 + *s->p++;
    for (unsigned j = 0; j < sizeof(*m) / 2; j++)
        ((u16 *)m)[j] = 1024;
    int st = 0, d = 1, b = 1, c = 1, e = 1;
#ifdef COMPACT_ARM9
    // One token reads fewer than 64 bytes even at maximum length and distance.
    // 一个符号即使用最大长度和距离，补读也少于 64 字节。
    u32 limit = cpu ? (u32)src + PREFIX_BYTES - sizeof(Header) - 64 : ~0u;
#endif
    for (int i = 0; i < end;) {
#ifdef COMPACT_ARM9
        if ((u32)s->p >= limit) {
            waitArchive();
            limit = ~0u;
        }
#endif
        int k = i & 1, n = 1;
        if (!get(s, &m->match[st][k])) {
            u16 *lit = m->lit[cpu ? (k << 2) + (i ? out[i - 1] >> 6 : 0) : 0];
#ifdef COMPACT_ARM9
            out[i] = readLiteral(s, lit, st >= 7 ? out[i - d] : 256);
            i++;
#else
            int t = 1;
            if (st >= 7) {
                int prev = out[i - d];
                while (t < 256) {
                    int a = (prev >> 7) & 1;
                    prev = (prev << 1) & 255;
                    int bit = get(s, lit + 256 + a * 256 + t);
                    t = t * 2 + bit;
                    if (a != bit)
                        break;
                }
            }
            while (t < 256)
                t = t * 2 + get(s, lit + t);
            out[i++] = t;
#endif
            st = st < 4 ? 0 : st < 10 ? st - 3 : st - 6;
            continue;
        }
        if (get(s, m->rep + st)) {
            if (!get(s, m->g0 + st)) {
                if (!get(s, &m->zero[st][k])) {
                    st = st < 7 ? 9 : 11;
                    goto copy;
                }
            } else {
                int q = b;
                if (get(s, m->g1 + st)) {
                    q = c;
                    if (get(s, m->g2 + st)) {
                        q = e;
                        e = c;
                    }
                    c = b;
                }
                b = d;
                d = q;
            }
            n = length(s, m->len + 1, k);
            st = st < 7 ? 8 : 11;
        } else {
            e = c;
            c = b;
            b = d;
            n = length(s, m->len, k);
            st = st < 7 ? 7 : 10;
            int slot = tree(s, m->slot[n < 5 ? n - 2 : 3], 6, 0);
            u32 dist = slot;
            if (slot >= 4) {
                int bits = (slot >> 1) - 1;
                dist = 2 + (slot & 1);
                if (slot < 14) {
                    dist <<= bits;
                    dist += tree(s, m->dist + dist, bits, 1);
                } else {
                    for (int j = bits; j > 4; j--) {
                        norm(s);
                        s->r >>= 1;
                        dist <<= 1;
                        if (s->c >= s->r) {
                            s->c -= s->r;
                            dist++;
                        }
                    }
                    dist = dist * 16 + tree(s, m->align, 4, 1);
                }
            }
            d = dist + 1;
        }
    copy:
        if (d <= 0 || d > i || n > end - i)
            return -1;
#ifdef COMPACT_ARM9
        // Distances 1 and 2 repeat a fixed word. For larger aligned
        // distances copy forward, since source and destination can overlap.
        // 距离 1、2 可展开为固定字。更大的对齐距离按正序复制，允许重叠。
        if (n >= 8 && (d == 1 || d == 2 || !(d & 3))) {
            while ((uintptr_t)(out + i) & 3) {
                out[i] = out[i - d];
                i++;
                n--;
            }
            u32 pattern = 0;
            if (d == 1)
                pattern = out[i - 1] * 0x01010101u;
            if (d == 2)
                pattern = *(const u16 *)(out + i - 2) * 0x10001u;
            while (n >= 4) {
                *(u32 *)(out + i) = d < 4 ? pattern : *(const u32 *)(out + i - d);
                i += 4;
                n -= 4;
            }
        }
#endif
        while (n--) {
            out[i] = out[i - d];
            i++;
        }
    }
    if (cpu)
        for (int i = 0; i + 3 < end; i += 2) {
            u16 *a = (u16 *)(out + i);
            u32 p = a[0], q;
            if ((p >> 11) == 30 && ((q = a[1]) >> 11) == 31) {
                u32 x = ((p & 255) | ((p & 0x700) << 11) | ((q & 2047) << 8)) - ((i + 4) >> 1);
                a[0] = 0xf000 | ((x >> 11) & 2047);
                a[1] = 0xf800 | (x & 2047);
                i += 2;
            }
        }
    return 0;
}
