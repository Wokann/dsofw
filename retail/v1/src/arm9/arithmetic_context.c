#include "hardware/math.h"
#include "arithmetic_context.h"

/* Preserve operand widths across thread switches. / 线程切换时保存操作数及其位宽设置。 */
void SaveArithmeticContext(struct ArithmeticContext *ctx)
{
    ctx->numerator = REG_DIV_NUMER;
    ctx->denominator = REG_DIV_DENOM;
    ctx->divisionMode = REG_DIVCNT & 3;
    ctx->squareRootParameter = REG_SQRT_PARAM;
    ctx->squareRootMode = REG_SQRTCNT & 1;
}

void RestoreArithmeticContext(const struct ArithmeticContext *ctx)
{
    REG_DIV_NUMER = ctx->numerator;
    REG_DIV_DENOM = ctx->denominator;
    REG_DIVCNT = ctx->divisionMode;
    REG_SQRT_PARAM = ctx->squareRootParameter;
    REG_SQRTCNT = ctx->squareRootMode;
}
