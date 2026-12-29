#ifndef FIXED_MATH_H
#define FIXED_MATH_H

#include "nitro/fx.h"
#include "sprite.h"

fx32 MultiplyFixed(fx32 a, fx32 b);
int DivideSigned(int x, int y);
fx32 Reciprocal(fx32 value);
void MatrixRotate(struct SpriteMatrix *m, fx32 sine, fx32 cosine);
void MatrixConcat(const struct SpriteMatrix *a, const struct SpriteMatrix *b, struct SpriteMatrix *result);

#endif
