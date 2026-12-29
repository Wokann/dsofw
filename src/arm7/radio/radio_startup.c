#pragma thumb off

#include "radio_startup.h"

extern u8 ServiceBssStart[], ServiceBssBytes[];

/* The stack grows down from the start of the driver workspace.
 * 驱动线程栈从工作区起点向低地址增长。 */
u8 RadioDriverWork[0x700];
u8 RadioDriverStack[0x600];
u8 RadioRecords[0x1c0];

int InitWirelessHeap(void);
void RadioCpuFastSet(const void *src, void *dst, u32 control);
void RadioStartThreads(struct RadioDriverConfig *config, struct RadioOptions *options);
void RadioSetEventFlags(u32 mask);

void InitWirelessRuntime(void)
{
    struct RadioDriverConfig config;
    struct RadioOptions options;

    if ((u32)ServiceBssBytes) {
        volatile u32 zero = 0;
        RadioCpuFastSet((const void *)&zero, ServiceBssStart,
                        0x01000000 | (((u32)ServiceBssBytes >> 2) & 0x1fffff));
    }
    /* StartRadioThreads sets both queues and the mode. / 两个队列和模式由启动线程的例程填写。 */
    config.work = RadioDriverWork;
    config.stackTop = RadioDriverStack + sizeof(RadioDriverStack);
    config.stackSize = sizeof(RadioDriverStack);
    config.priority = 10;
    config.allocator.mode = 0;
    config.allocator.source.system.arena = 8;
    config.allocator.source.system.heap = InitWirelessHeap();
    config.records = RadioRecords;
    config.recordBytes = sizeof(RadioRecords);
    options.dma = 3;
    config.dmaLimit = 64;
    options.replyPriority = 9;
    options.commandPriority = 11;
    RadioStartThreads(&config, &options);
    RadioSetEventFlags(0x40000000);
}
