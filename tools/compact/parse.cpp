// Iterative LZ parser. Keep several recent-distance histories per byte.
// 每个位置保留多条匹配历史，按上一轮编码的统计结果重新估算代价。
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstddef>
#include <cstring>
#include <fstream>
#include <vector>
#include <iostream>
#include <iterator>
#include "codec.h"
using namespace std;

int cpu, beam, shift = PROGRAM_RATE;
vector<u8> x, out;
Model m, prior;
static Mixer mixer;
static int position;
static bool estimateLiterals;
int price[2049], freq[sizeof(Model) / 2][2];
uint64_t low;
u32 range_;
void emit()
{
    if (low >> 32) {
        int i = out.size() - 1;
        while (++out[i] == 0)
            --i;
    }
    out.push_back(low >> 24);
    low = (low & 0xffffff) << 8;
}
template <int mode> inline int bit(u16 &p, int b)
{
    int cost = price[b ? 2048 - p : p];
    if (mode == 2) {
        unsigned index = ((const u8 *)&p - (const u8 *)&m) / sizeof(u16);
        constexpr unsigned first = offsetof(Model, lit) / sizeof(u16);
        freq[index][b]++;
        u32 cut = index < first ? (u32)(((uint64_t)range_ * p) >> 11)
                                : mixCut(&mixer, (index - first) % 768, p, position & 1,
                                         range_, 0, b);
        if (b)
            low += cut, range_ -= cut;
        else
            range_ = cut;
        if (range_ < 0x1000000)
            emit(), range_ <<= 8;
    }
    if (mode)
        p += b ? -(p >> shift) : ((2048 - p) >> shift);
    return cost;
}
template <int mode> inline int tree2(u16 *p, int n, int x, bool rev = false)
{
    int t = 1, c = 0;
    for (int j = 0; j < n; j++) {
        int b = x >> (rev ? j : n - 1 - j) & 1;
        c += bit<mode>(p[t], b);
        t = t * 2 + b;
    }
    return c;
}
template <int M> inline int lenCost(Length &p, int k, int n)
{
    int a = bit<M>(p.flag[0], n >= 10);
    if (n < 10)
        return a + tree2<M>(p.low[k], 3, n - 2);
    a += bit<M>(p.flag[1], n >= 18);
    return a + (n < 18 ? tree2<M>(p.mid[k], 3, n - 10) : tree2<M>(p.high, 8, n - 18));
}
template <int M> int distCost(int n, int d)
{
    unsigned z = d - 1;
    int b = z < 4 ? 0 : 30 - __builtin_clz(z);
    int slot = b ? b * 2 + (z >> b) : z;
    int cost = tree2<M>(m.slot[min(n - 2, 3)], 6, slot);
    if (b) {
        if (b < 6)
            cost += tree2<M>(m.dist + ((z >> b) << b), b, z, true);
        else {
            if (M == 2)
                for (int i = b - 1; i >= 4; i--) {
                    range_ >>= 1;
                    if (z >> i & 1)
                        low += range_;
                    if (range_ < 0x1000000)
                        emit(), range_ <<= 8;
                }
            cost += (b - 4) * 256 + tree2<M>(m.align, 4, z, true);
        }
    }
    return cost;
}
struct State {
    int s, r[4];
};
struct Token {
    int n, op;
};
template <int M> inline int token(State &a, int i, int op, int n)
{
    int k = i & 1, s = a.s;
    int cost = bit<M>(m.match[s][k], op != 0);
    if (!op) {
        int t = 1, match = s >= 7, prev = match ? x[i - a.r[0]] : 0;
        u16 *l = m.lit[cpu ? k * 4 + (i ? x[i - 1] >> 6 : 0) : 0];
        for (int j = 7; j >= 0; j--) {
            int b = (x[i] >> j) & 1, z = prev >> j & 1;
            unsigned node = t + (match ? 256 + z * 256 : 0);
            if (M == 0 && estimateLiterals) {
                // Use the same counters as the encoder, without changing them
                // while comparing alternatives at this position.
                // 估价时沿用编码端的计数，同一位置的候选路径只读这些计数。
                int p = literalPrediction(&mixer, node, l[node], k);
                cost += price[max(1, ((b ? p : 65536 - p) + 16) >> 5)];
            } else {
                if (M == 1)
                    observeLiteral(&mixer, node, b);
                cost += bit<M>(l[node], b);
            }
            t = t * 2 + b;
            match &= z == b;
        }
        a.s = s < 4 ? 0 : s < 10 ? s - 3 : s - 6;
        return cost;
    }
    cost += bit<M>(m.rep[s], op < 0);
    if (op < 0) {
        int f = -op - 1;
        cost += bit<M>(m.g0[s], f != 0);
        if (!f) {
            cost += bit<M>(m.zero[s][k], n != 1);
            if (n == 1) {
                a.s = s < 7 ? 9 : 11;
                return cost;
            }
        } else {
            cost += bit<M>(m.g1[s], f != 1);
            if (f > 1)
                cost += bit<M>(m.g2[s], f == 3);
        }
        int d = a.r[f];
        for (int j = f; j > 0; j--)
            a.r[j] = a.r[j - 1];
        a.r[0] = d;
        a.s = s < 7 ? 8 : 11;
    } else {
        for (int j = 3; j > 0; j--)
            a.r[j] = a.r[j - 1];
        a.r[0] = op;
        a.s = s < 7 ? 7 : 10;
    }
    if (M || n > 0) {
        cost += lenCost<M>(m.len[op < 0], k, n);
        if (op > 0)
            cost += distCost<M>(n, op);
    }
    return cost;
}
int match(int i, int d)
{
    if (i < d)
        return 0;
    int j = 0, e = min(273, int(x.size()) - i);
    while (j + 8 <= e && !memcmp(&x[i + j], &x[i - d + j], 8))
        j += 8;
    while (j < e && x[i + j] == x[i - d + j])
        j++;
    return j;
}
vector<vector<Token>> intervals;
void prepare(bool alternatives)
{
    int n = x.size();
    intervals.resize(n);
    vector<int> head(65536, -1), next(n, -1);
    for (int i = 0; i < n - 1; i++) {
        int k = x[i] * 256 + x[i + 1], mx = 1;
        next[i] = head[k];
        head[k] = i;
        // A farther match of the same length can seed a useful repeat
        // distance later. Keep a bounded set for the full program image.
        // 较远的等长匹配可让后续指令复用距离，限制候选数以控制打包时间。
        int limit = alternatives ? 5000 : 900;
        int extra = alternatives ? 24 : 0;
        for (int j = next[i]; j >= 0 && limit--; j = next[j]) {
            if (i + mx >= n)
                break;
            if ((!extra || mx < 3) && x[j + mx] != x[i + mx])
                continue;
            int len = match(i, i - j);
            if (len <= mx) {
                if (len < 3 || !extra)
                    continue;
                --extra;
            }
            if (len > 2 || i - j < 2048)
                intervals[i].push_back({len, i - j});
            mx = max(mx, len);
            if (mx == 273)
                break;
        }
    }
}
struct Node {
    State a;
    int cost;
    short parent, n;
    int op;
};
vector<Token> solve(const vector<Token> &prev, int it, bool dense)
{
    // The smaller profile gives a little less weight to decoder work.
    // 紧凑模式略微降低解码开销在路径选择中的权重。
    const int literalCost = cpu ? (dense ? 15 : 115) : (dense ? 30 : 280);
    const int distanceCost = cpu ? (dense ? 0 : 95) : (dense ? 40 : 250);
    int n = x.size();
    vector<int> num(n + 1);
    vector<Node> dp((n + 1) * beam);
    dp[0] = {{0, {1, 1, 1, 1}}, 0, 0, 0, 0};
    num[0] = 1;
    m = prior;
    int pi = 0, pj = 0;
    State ps = dp[0].a;
    estimateLiterals = it != 0;
    initMixer(&mixer, cpu);
    for (int i = 0; i < n; i++) {
        if (it && pi < i) {
            auto a = prev[pj++];
            beginLiteral(&mixer, x.data(), pi, cpu);
            token<1>(ps, pi, a.op, a.n);
            pi += a.n;
        }
        beginLiteral(&mixer, x.data(), i, cpu);
        Node *base = &dp[i * beam];
        if (!num[i])
            continue;
        sort(base, base + num[i], [](const Node &a, const Node &b) { return a.cost < b.cost; });
        int lens[2][274] = {};
        auto add = [&](int j, State a, int cost, int op, int l) {
            Node *dest = &dp[(i + l) * beam];
            int &cnt = num[i + l];
            int worst = 0;
            for (int f = 0; f < cnt; f++) {
                if (dest[f].a.r[0] == a.r[0] && dest[f].a.s == a.s && dest[f].a.r[1] == a.r[1]) {
                    if (dest[f].cost > cost)
                        dest[f] = {a, cost, (short)j, (short)l, op};
                    return;
                }
                if (dest[f].cost > dest[worst].cost)
                    worst = f;
            }
            if (cnt < beam)
                worst = cnt++;
            else if (dest[worst].cost <= cost)
                return;
            dest[worst] = {a, cost, (short)j, (short)l, op};
        };
        for (int j = 0; j < num[i]; j++) {
            auto u = base[j];
            if (u.cost > base[0].cost + 2200)
                break;
            State a = u.a;
            // Charge a little extra for decoding eight mixed literal bits.
            // Reusing a recent distance also avoids a distance tree.
            // 略微提高字面量估价，优先复用免解距离树的近期匹配。
            int c = token<0>(a, i, 0, 1) + literalCost;
            add(j, a, u.cost + c, 0, 1);
            auto emitMatch = [&](int op, int lo, int hi) {
                a = u.a;
                int p = u.cost + token<0>(a, i, op, 0);
                if (op > 0)
                    p += distanceCost;
                if (hi > 48)
                    lo = max(lo, hi - 3);
                int dc = 0;
                for (int l = lo; l <= hi; l++) {
                    if (op > 0 && (l == lo || l <= 5))
                        dc = distCost<0>(l, op);
                    int &lc = lens[op < 0][l];
                    if (!lc)
                        lc = lenCost<0>(m.len[op < 0], i & 1, l);
                    add(j, a, p + lc + dc, op, l);
                }
            };
            for (int r = 0; r < 4; r++) {
                int hi = match(i, u.a.r[r]);
                if (!hi)
                    continue;
                if (!r) {
                    a = u.a;
                    c = token<0>(a, i, -1, 1);
                    add(j, a, u.cost + c, -1, 1);
                }
                if (hi > 1)
                    emitMatch(-1 - r, 2, hi);
            }
            // Try the additional distances only on the cheapest history.
            // 额外距离只在代价最低的历史上试算。
            bool alternatives = cpu && dense;
            if (j < (alternatives ? 1 : 4)) {
                int lo = 2;
                for (auto z : intervals[i]) {
                    if (z.op != u.a.r[0])
                        emitMatch(z.op, alternatives ? (z.op < 2048 ? 2 : 3) : lo, z.n);
                    lo = z.n + 1;
                }
            }
        }
    }
    Node *dst = &dp[n * beam];
    int k = min_element(dst, dst + num[n], [](auto &a, auto &b) { return a.cost < b.cost; }) - dst;
    vector<Token> path;
    while (n) {
        auto z = dp[n * beam + k];
        path.push_back({z.n, z.op});
        k = z.parent;
        n -= z.n;
    }
    reverse(path.begin(), path.end());
    return path;
}
vector<u8> encode(vector<u8> input, bool program, bool dense)
{
    x = std::move(input);
    cpu = program;
    shift = program ? PROGRAM_RATE : RESOURCE_RATE;
    beam = 24;
    int iterations = program ? 24 : 18;
    intervals.clear();
    vector<u8> result;
    for (int i = 1; i < 2049; i++)
        price[i] = round(-log2(i / 2048.) * 256);
    prepare(program && dense);
    memset(&prior, 0, sizeof prior);
    fill_n((u16 *)&prior, sizeof(Model) / 2, 1024);
    vector<Token> path;
    size_t best = 1e9;
    for (int it = 0; it < iterations; it++) {
        path = solve(path, it, dense);
        out = {0};
        range_ = ~0u;
        low = 0;
        State a = {0, {1, 1, 1, 1}};
        int i = 0;
        fill_n((u16 *)&m, sizeof(Model) / 2, 1024);
        memset(freq, 0, sizeof(freq));
        initMixer(&mixer, cpu);
        for (auto t : path) {
            position = i;
            beginLiteral(&mixer, x.data(), i, program);
            token<2>(a, i, t.op, t.n);
            i += t.n;
        }
        for (int j = 0; j < 4; j++)
            emit();

        if (out.size() < best) {
            best = out.size();
            result = out;
        }
        for (unsigned j = 0; j < sizeof(Model) / 2; j++) {
            int a = freq[j][0], b = freq[j][1];
            ((u16 *)&prior)[j] = it % 3 == 2 ? 1024 : round(2048. * (a + 1) / (a + b + 2));
            ((u16 *)&prior)[j] = clamp<int>(((u16 *)&prior)[j], 32, 2016);
        }
    }
    return result;
}
