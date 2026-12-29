#ifndef PXI_FIFO_H
#define PXI_FIFO_H

#include "hardware/ipc.h"
#include "types.h"

typedef void (*ReceiveCallback)(u32 tag, u32 data, int error);

enum {
    SEND_FULL = 2,
    SEND_CLEAR = 8,
    RECV_IRQ_ENABLE = 0x400,
    RECV_EMPTY = 0x100,
    FIFO_ERROR = 0x4000,
    FIFO_ENABLE = 0x8000,
    FIFO_IRQ = 0x40000,
    SEND_ERROR = -1,
    SEND_BUSY = -2,
    RECV_ERROR = -3,
    RECV_BUSY = -4
};

union Message {
    struct {
        u32 tag : 5;
        u32 error : 1;
        u32 data : 26;
    } fields;
    u32 raw;
};

void Arm7InitPxi(void);
void Arm7SetPxiReceiveCallback(u32 tag, ReceiveCallback callback);
int Arm7SendPxiWord(u32 tag, u32 data, int error);

void InitPxi(void);
void Arm9SetPxiReceiveCallback(u32 tag, ReceiveCallback callback);
int SendPxiWord(u32 tag, u32 data, int error);
int IsPxiCallbackReady(u32 tag, u32 cpu);

#endif
