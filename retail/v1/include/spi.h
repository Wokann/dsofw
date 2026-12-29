#ifndef SPI_H
#define SPI_H

#include "arm7_queue.h"

#define SPI_CONTROL (*(volatile u16 *)0x040001c0)
#define SPI_DATA (*(volatile u16 *)0x040001c2)

enum { SPI_BUSY = 0x80, SPI_FLASH = 0x100, SPI_HOLD = 0x800, SPI_ENABLE = 0x8000 };
void Arm7SwiWaitByLoop(u32 count);

static inline void WaitSpi(void)
{
    while (SPI_CONTROL & SPI_BUSY)
        Arm7SwiWaitByLoop(1);
}

static inline u16 ReadSpiByte(void)
{
    return SPI_DATA & 0xff;
}

enum { TOUCH_DEVICE, FLASH_DEVICE, POWER_DEVICE = 3, EXTERNAL_DEVICE, SPI_NONE };
enum { TOUCH_TAG = 6, FLASH_TAG = 4, POWER_TAG = 8 };
enum { UNKNOWN_COMMAND = 1, BAD_ARGUMENT, BAD_STATE, BUSY };
enum { START_WORD = 1 << 25, END_WORD = 1 << 24 };

struct SpiTask {
    u32 device;
    u32 command;
    u32 args[4];
};

int QueueSpiTask(u32 device, u32 command, u16 count, ...);
void ReplySpi(u16 command, u16 value);
int SpiAvailable(int device);
void ClaimSpi(int device);
void ReleaseSpi(int device);

void LockSpi(u32 id);
void UnlockSpi(u32 id);
void InitSpi(u32 priority);

void EnableFlashWrite(void);
void DisableFlashWrite(void);
void ReadFlashStatus(u8 *status);
void Arm7ReadFlash(u32 offset, u32 size, u8 *dest);
void WriteFlashPage(u32 offset, u16 size, const u8 *src);
void EraseFlashPage(u32 offset);
#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    void EraseFlashChip(void);
    void ReadFlashId(u8 *id);
    void SendFlashFF(void);
#endif

void ReceivePowerWord(u32 word);
void ExecutePowerTask(struct SpiTask *task);
void InitPmic(void);

#endif
