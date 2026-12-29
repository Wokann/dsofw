#pragma once
#include "tables.h"

/* Refine the LZ estimate using bit position, halfword parity and the two
 * preceding bytes. No trained state is stored in flash. Both ends learn
 * from the same sequence of bits, resetting between programs and P5. */
enum { FEATURES = 6 };
typedef struct {
    u8 counts[1 << 19];
    int weights[10][FEATURES];
    int *selected, feature[FEATURES];
    u8 *slot[FEATURES];
    int probability;
} Mixer;

static void initMixer(Mixer *m)
{
    for (unsigned i = 0; i < sizeof(*m); i++)
        ((u8 *)m)[i] = 0;
    for (int i = 0; i < 10; i++)
        m->weights[i][0] = 4096;
}

static u32 predict(Mixer *m, const Model *model, const u16 *p, const u8 *data, u32 i)
{
    u32 k = ((const u8 *)p - (const u8 *)model) / 2;
    u32 first = ((const u8 *)model->lit - (const u8 *)model) / 2;
    u32 j = k >= first ? (k - first) & 255 : k + 256;
    u32 type = k >= first ? 0 : k < 24 ? 1 : k < 96 ? 2 : k < 1150 ? 3 : 4;
    u32 x = i ? data[i - 1] : 0, y = i > 1 ? data[i - 2] : 0;
    u32 keys[FEATURES] = {0, j + 256 * (i & 1), j * 256 + x, j * 256 + y, k, j * 8 + (x >> 5)};
    int *w = m->selected = m->weights[type * 2 + (i & 1)];
    int sum = w[0] * (m->feature[0] = odds[*p >> 4]);
    for (unsigned b = 1; b < FEATURES; b++) {
        u32 index = ((keys[b] * 37 + b) * 2654435769u) >> 13;
        u8 *slot = m->slot[b] = &m->counts[index];
        int f = m->feature[b] = lg[*slot >> 4] - lg[*slot & 15];
        sum += w[b] * f;
    }
    int ix = sum >> 14;
    u32 q = sig[ix < -128 || ix > 128 ? 128 : ix < 0 ? -ix : ix];
    m->probability = ix < 0 ? q : 65536 - q;
    return 65536 - m->probability;
}

static void observe(Mixer *m, int bit)
{
    int err = bit * 65536 - m->probability;
    for (int b = 0; b < FEATURES; b++) {
        m->selected[b] += (m->feature[b] * err + 32768) >> 16;
        if (b) {
            u8 *p = m->slot[b];
            unsigned a = (*p >> (4 * bit)) & 15, c = (*p >> (4 - 4 * bit)) & 15;
            if (a < 15)
                a++;
            if (c > 3)
                c = 1 + c / 2;
            *p = (a << (4 * bit)) | (c << (4 - 4 * bit));
        }
    }
}
