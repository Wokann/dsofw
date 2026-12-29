#include "hardware/math.h"
#include "fixed_math.h"

typedef long long fx64;

#define DIV_BUSY    0x8000
#define ONE         (1 << 12)

void StartReciprocal(fx32 value);
fx32 ReadReciprocal(void);

#pragma thumb off
fx32 MultiplyFixed(fx32 a, fx32 b)
{
    return ((fx64)a * b + (ONE >> 1)) >> 12;
}
#pragma thumb on

fx32 Reciprocal(fx32 value)
{
    StartReciprocal(value);
    return ReadReciprocal();
}

fx32 ReadReciprocal(void)
{
    while (REG_DIVCNT & DIV_BUSY) {}
    return (REG_DIV_RESULT_S + (1 << 19)) >> 20;
}

void StartReciprocal(fx32 value)
{
    REG_DIVCNT = 1;
    REG_DIV_NUMER_S = (fx64)ONE << 32;
    REG_DIV_DENOM_S = (unsigned)value;
}

int DivideSigned(int x, int y)
{
    REG_DIVCNT = 0;
    REG_DIV_NUMER_L = x;
    REG_DIV_DENOM_S = (unsigned)y;
    while (REG_DIVCNT & DIV_BUSY) {}
    return REG_DIV_RESULT_L;
}

void MatrixConcat(const struct SpriteMatrix *a, const struct SpriteMatrix *b, struct SpriteMatrix *result)
{
    struct SpriteMatrix tmp;
    struct SpriteMatrix *m = result == b ? &tmp : result;
    fx32 x = a->xx, y = a->xy;

    m->xx = ((fx64)x * b->xx + (fx64)y * b->yx) >> 12;
    m->xy = ((fx64)x * b->xy + (fx64)y * b->yy) >> 12;
    x = a->yx;
    y = a->yy;
    m->yx = ((fx64)x * b->xx + (fx64)y * b->yx) >> 12;
    m->yy = ((fx64)x * b->xy + (fx64)y * b->yy) >> 12;
    if (m == &tmp)
        *result = tmp;
}

void MatrixRotate(struct SpriteMatrix *m, fx32 sine, fx32 cosine)
{
    m->xx = cosine;
    m->xy = sine;
    m->yx = -sine;
    m->yy = cosine;
}
