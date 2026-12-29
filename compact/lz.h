typedef struct {
    u16 flag[2], low[2][8], mid[2][8], high[256];
} Length;
typedef struct {
    u16 match[12][2], rep[12], g0[12], g1[12], g2[12], zero[12][2];
    Length len[2];
    u16 slot[4][64], dist[128], align[16], lit[8][768];
} Model;
#include "mix.h"
typedef struct {
    u32 r, c, rate;
    const u8 *p;
    Mixer *mix;
    Model *model;
    const u8 *out;
    u32 position;
} RC;
static void norm(RC *s)
{
    if (s->r < 0x1000000) {
        s->r <<= 8;
        s->c = s->c * 256 + *s->p++;
    }
}
static int get(RC *s, u16 *p)
{
    norm(s);
    u32 prob = predict(s->mix, s->model, p, s->out, s->position);
    u32 cut = (u32)(((unsigned long long)s->r * prob) >> 16);
    observe(s->mix, s->c >= cut);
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
static int length(RC *s, Length *m, int k)
{
    if (!get(s, m->flag))
        return 2 + tree(s, m->low[k], 3, 0);
    if (!get(s, m->flag + 1))
        return 10 + tree(s, m->mid[k], 3, 0);
    return 18 + tree(s, m->high, 8, 0);
}
// The output also serves as the dictionary. / 直接用已输出的数据作为字典。
static int unpack(u8 *out, int end, const u8 *src, Model *m, Mixer *mix, int cpu)
{
    RC v = {~0u, 0, cpu ? 5u : 4u, src + 1, mix, m, out, 0}, *s = &v;
    initMixer(mix);
    for (int j = 0; j < 4; j++)
        s->c = s->c * 256 + *s->p++;
    for (unsigned j = 0; j < sizeof(*m) / 2; j++)
        ((u16 *)m)[j] = 1024;
    int st = 0, d = 1, b = 1, c = 1, e = 1;
    for (int i = 0; i < end;) {
        s->position = i;
        int k = i & 1, n = 1;
        if (!get(s, &m->match[st][k])) {
            u16 *lit = m->lit[cpu ? (k << 2) + (i ? out[i - 1] >> 6 : 0) : 0];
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
        while (n--) {
            out[i] = out[i - d];
            i++;
        }
    }
    if (cpu)
        for (int i = 0; i + 3 < end; i += 2) {
            u8 *a = out + i;
            if ((a[1] & 248) == 240 && (a[3] & 248) == 248) {
                u32 x =
                    (((a[1] & 7) << 19) | ((a[3] & 7) << 16) | (a[2] << 8) | a[0]) - ((i + 4) >> 1);
                a[0] = x >> 11;
                a[1] = 240 | ((x >> 19) & 7);
                a[2] = x;
                a[3] = 248 | ((x >> 8) & 7);
                i += 2;
            }
        }
    return 0;
}
