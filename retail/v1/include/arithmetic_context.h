#ifndef ARITHMETIC_CONTEXT_H
#define ARITHMETIC_CONTEXT_H

#include "types.h"

struct ArithmeticContext {
    u64 numerator;
    u64 denominator;
    u64 squareRootParameter;
    u16 divisionMode;
    u16 squareRootMode;
};

#endif
