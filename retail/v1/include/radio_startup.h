#ifndef RADIO_STARTUP_H
#define RADIO_STARTUP_H

#include "thread.h"

struct WlAllocator {
    int mode;
    union {
        u32 words[2];
        struct {
            int arena, heap;
        } system;
        struct {
            void *(*alloc)(u32);
            void (*free)(void *);
        } custom;
    } source;
};

struct RadioDriverConfig {
    void *work, *stackTop;
    u32 stackSize;
    int priority;
    void *requests, *replies;
    int dmaChannel;
    u32 dmaLimit;
    struct WlAllocator allocator;
    void *records;
    u32 recordBytes;
};

struct RadioOptions {
    u32 dma, replyPriority, commandPriority;
};

void RadioCreateThread(struct Thread *thread, ThreadEntry entry, void *arg, u8 *top,
                       u32 size, u32 priority);
void RadioWakeThread(struct Thread *thread);
u16 InitRadioDriver(struct RadioDriverConfig *config);
void StartRadioThreads(struct RadioDriverConfig *config, struct RadioOptions *options);

#endif
