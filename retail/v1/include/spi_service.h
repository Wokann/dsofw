#ifndef SPI_SERVICE_H
#define SPI_SERVICE_H

#include "spi.h"
#include "pxi_fifo.h"

struct SpiManager {
    int busy, owner;
    struct Thread worker;
    u8 stack[0x200];
    struct MessageQueue queue;
    void *messages[16];
    struct SpiTask tasks[16];
    unsigned next;
    ThreadQueue waiters;
    u32 lockId;
};

extern struct SpiManager Spi;

void Arm7FillBytes(void *dest, int value, u32 size);
void InitTouchService(void);
void InitFlashService(void);
void ReceiveSpiWord(u32 tag, u32 word, int error);
void SpiWorker(void *arg);

void ReceiveTouchWord(u32 word);
void ReceiveFlashWord(u32 word);
void ExecuteTouchTask(struct SpiTask *task);
void ExecuteFlashTask(struct SpiTask *task);

#endif
