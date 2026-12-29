#include "spi_service.h"

struct SpiManager Spi;
static u16 SpiReady;

void InitSpi(u32 priority)
{
    int i;

    if (SpiReady)
        return;
    SpiReady = 1;
    Spi.busy = 0;
    Spi.owner = SPI_NONE;
    InitTouchService();
    InitFlashService();
    InitPmic();
    Arm7InitPxi();
    Arm7SetPxiReceiveCallback(TOUCH_TAG, ReceiveSpiWord);
    Arm7SetPxiReceiveCallback(POWER_TAG, ReceiveSpiWord);
    Arm7SetPxiReceiveCallback(FLASH_TAG, ReceiveSpiWord);
    Arm7InitMessageQueue(&Spi.queue, Spi.messages, 16);
    for (i = 0; i < 16; i++)
        Arm7FillBytes(&Spi.tasks[i], 0, sizeof(struct SpiTask));
    Spi.next = 0;
    Spi.waiters = 0;
    Arm7CreateThread(&Spi.worker, SpiWorker, 0, Spi.stack + sizeof(Spi.stack),
                     sizeof(Spi.stack), priority);
    Arm7WakeThread(&Spi.worker);
}

void LockSpi(u32 id)
{
    u32 mask;

    for (;;) {
        mask = Arm7DisableIrq();
        if (!Spi.busy)
            break;
        Arm7RestoreIrq(mask);
        Arm7SleepThread(&Spi.waiters);
    }
    ClaimSpi(EXTERNAL_DEVICE);
    Spi.lockId = id;
    Arm7RestoreIrq(mask);
}

void UnlockSpi(u32 id)
{
    if (Spi.busy && Spi.owner == EXTERNAL_DEVICE && Spi.lockId == id) {
        u32 mask = Arm7DisableIrq();
        Spi.owner = SPI_NONE;
        Spi.busy = 0;
        Spi.lockId = 0;
        Arm7RestoreIrq(mask);
        Arm7WakeThreads(&Spi.waiters);
    }
}
