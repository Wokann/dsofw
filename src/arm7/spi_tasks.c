#include "spi_service.h"
#include "pxi_fifo.h"

void ReplySpi(u16 command, u16 value)
{
    /* Groups 0x40 and 0x50 have no tag assignment in V1 (incoming r5).
     * V1 未给 0x40 和 0x50 组分配标签，沿用入口的 r5。 */
    u32 tag;
    u32 data;

    switch (command & 0x70) {
    case 0x00:
    case 0x10:
        tag = TOUCH_TAG;
        break;
    case 0x60:
    case 0x70:
        tag = POWER_TAG;
        break;
    case 0x20:
    case 0x30:
        tag = FLASH_TAG;
        break;
    }
    data = START_WORD | END_WORD | (((command & 0xff) | 0x80) << 8) | (value & 0xff);
    while (Arm7SendPxiWord(tag, data, 0) < 0)
        ;
}

int SpiAvailable(int device)
{
    return !Spi.busy;
}

void ClaimSpi(int device)
{
    Spi.busy = 1;
    Spi.owner = device;
}

void ReleaseSpi(int device)
{
    if (Spi.owner == device) {
        Spi.owner = SPI_NONE;
        Spi.busy = 0;
        Arm7WakeThreads(&Spi.waiters);
    }
}

int QueueSpiTask(u32 device, u32 command, u16 count, ...)
{
    u32 mask;
    u32 args;
    int i;
    unsigned index;

    if (count > 4)
        return 0;
    mask = Arm7DisableIrq();
    Spi.tasks[Spi.next].device = device;
    Spi.tasks[Spi.next].command = command;

    /* MWCC spills r0-r3 in front of the stacked arguments. Each slot is one word.
     * MWCC 把 r0–r3 保存到栈参数前，连同 16 位的 count 都按整字占位。 */
    args = ((u32)&count & ~3UL) + sizeof(u32);
    for (i = 0; i < count; i++) {
        args += sizeof(u32);
        Spi.tasks[Spi.next].args[i] = *(const u32 *)(args - sizeof(u32));
    }

    index = Spi.next;
    Spi.next = (index + 1) & 15;
    Arm7RestoreIrq(mask);

    return Arm7SendMessage(&Spi.queue, &Spi.tasks[index], 0);
}

void SpiWorker(void *arg)
{
    void *message;
    struct SpiTask *task;

    for (;;) {
        Arm7ReceiveMessage(&Spi.queue, &message, MESSAGE_BLOCK);
        task = message;
        switch (task->device) {
        case TOUCH_DEVICE:
            ExecuteTouchTask(task);
            break;
        case POWER_DEVICE:
            ExecutePowerTask(task);
            break;
        case FLASH_DEVICE:
            ExecuteFlashTask(task);
            break;
        }
    }
}

void ReceiveSpiWord(u32 tag, u32 word, int error)
{
    if (error)
        return;
    switch (tag) {
    case TOUCH_TAG:
        ReceiveTouchWord(word);
        break;
    case POWER_TAG:
        ReceivePowerWord(word);
        break;
    case FLASH_TAG:
        ReceiveFlashWord(word);
        break;
    }
}
