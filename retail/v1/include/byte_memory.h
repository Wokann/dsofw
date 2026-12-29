#ifndef BYTE_MEMORY_H
#define BYTE_MEMORY_H

#include "types.h"

int CompareBytes(const void *lhs, const void *rhs, u32 size);
void *FillAndReturn(void *dst, int value, u32 size);

#endif
