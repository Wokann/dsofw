#ifndef ARM9_CACHE_H
#define ARM9_CACHE_H

#include "types.h"

void CleanDataCacheRange(const void *addr, u32 size);
void InvalidateDataCacheRange(const void *addr, u32 size);

#endif
