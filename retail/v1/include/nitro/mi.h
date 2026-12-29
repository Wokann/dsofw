#ifndef NITRO_MI_H
#define NITRO_MI_H

#include "types.h"

void MI_CpuCopy8(const void *src, void *dst, u32 size);
void MI_CpuFill8(void *dst, int value, int size);

void MIi_CpuClear16(u16 value, void *dst, u32 size);
void MIi_CpuClear32(u32 value, void *dst, u32 size);
void MIi_CpuClearFast(u32 value, void *dst, u32 size);
void MIi_CpuCopy16(const void *src, void *dst, u32 size);
void MIi_CpuCopy32(const void *src, void *dst, u32 size);
void MIi_CpuCopyFast(const void *src, void *dst, u32 size);
u32 MI_SwapWord(u32 value, volatile u32 *dst);

#endif
