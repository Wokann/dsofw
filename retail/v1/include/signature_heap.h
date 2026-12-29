#ifndef SIGNATURE_HEAP_H
#define SIGNATURE_HEAP_H

#include "types.h"

enum { HEAP_WORDS = 0x2000 };
#define BLOCK_FREE 0xf055550f
#define BLOCK_USED 0xf0aaaa0f
#define HEAP_END (SignatureHeap + HEAP_WORDS)

extern u32 SignatureHeap[HEAP_WORDS];

void InitSignatureHeap(void);
void *AllocSignatureBlock(int bytes);
void FreeSignatureBlock(void *data);
void *CopySignatureBytes(void *dst, const void *src, u32 size);
void *FillSignatureBytes(void *dst, int value, u32 size);

#endif
