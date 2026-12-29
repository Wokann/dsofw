#ifndef BOOT_CHANNEL_H
#define BOOT_CHANNEL_H

#include "pxi_fifo.h"

struct BootParameters {
    volatile u16 mode;
    unsigned char scan[0x3c];
};

#define BOOT_PARAMETERS ((struct BootParameters *)0x027ffc40)
enum { BOOT_PARAMETER_LOCAL = 1, BOOT_PARAMETER_DOWNLOAD = 2 };

extern void (*PxiChannel1UserCallbackSlot)(void);
void InitPxiChannel1Callback(void (*callback)(void));
void PxiChannel1Callback(u32 tag, u32 data, int error);

#endif
