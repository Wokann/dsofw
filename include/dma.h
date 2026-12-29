#ifndef DMA_H
#define DMA_H

#include "types.h"

struct DmaChannel {
    const volatile void *source;
    void *destination;
    u32 control;
};

void SetDmaChannelRegisters(u32 channel, const volatile void *src, void *dst, u32 control);
void SetWramBank(unsigned mode);
void StopDma(u32 channel);
void DmaCopy16(u32 channel, const void *src, void *dst, u32 size);
void DmaCopy32(u32 channel, const void *src, void *dst, u32 size);
void DmaFill32(u32 channel, void *dst, u32 value, u32 size);

#endif
