#ifndef SHA1_H
#define SHA1_H

#include "types.h"

struct Sha1Context {
    u32 state[5];
    u32 bitsLow, bitsHigh;
    u32 block[16];
    u32 used;
    void (*transform)(struct Sha1Context *, const void *, u32);
};

void Sha1Init(struct Sha1Context *ctx);
void Sha1Update(struct Sha1Context *ctx, const void *src, u32 size);
void Sha1Final(u8 *out, struct Sha1Context *ctx);
void Sha1Transform(struct Sha1Context *ctx, const void *src, u32 size);

#endif
