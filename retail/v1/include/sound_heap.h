#ifndef SOUND_HEAP_H
#define SOUND_HEAP_H

#include "heap.h"

struct SoundHeap;
typedef void (*SoundDispose)(void *data, u32 size, u32 arg1, u32 arg2);

void *AllocSoundMemory(struct SoundHeap *heap, u32 size, SoundDispose dispose, u32 arg1, u32 arg2);
void DestroySoundHeap(struct SoundHeap *heap);
struct SoundHeap *CreateSoundHeap(void *base, u32 size);

#endif
