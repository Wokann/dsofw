#include "hardware/interrupt.h"
#include "boot_transfer.h"
#include "boot_info.h"
#include "spi.h"

#define DISPSTAT (*(volatile u16 *)0x04000004)
#define VCOUNT (*(volatile u16 *)0x04000006)

u32 Arm7SetIrqMask(u32 mask);
u32 Arm7ClearIrqFlags(u32 mask);
void Arm7StopDma(int channel);

static inline void ClearWords(void *dst, u32 words)
{
    u32 zero = 0;
    Arm7SwiCpuFastSet(&zero, dst, 0x01000000 | (words & 0x1fffff));
}

void ResetArm7Peripherals(void)
{
    int i;

#if (FW_REGION == INTL && FW_INTL_VERSION == 6) || defined(NTR)
    (void)REG_IME;
    REG_IME = 0;
    Arm7SetIrqMask(0);
#endif
    {
        u32 zero = 0;
        u32 dst = (u32)Arm7BssEnd;
        u32 words = ((u32)PxiStart - dst) >> 2;

        Arm7SwiCpuFastSet(&zero, (void *)dst, 0x01000000 | (words & 0x1fffff));
    }
    for (i = 0; i <= 3; i++)
        Arm7StopDma(i);
    ClearWords((void *)0x040000b0, 0x23);
    ClearWords((void *)0x04000400, 0x41);
    ClearWords((void *)0x04000508, 5);
    DISPSTAT = 0;
    SPI_CONTROL = 0;
    REG_IPCFIFOCNT = 0x4008;
    Arm7ClearIrqFlags(~0);
}

#pragma thumb off

void WaitVCount200ThenEnterAgbMode(void)
{
    /* Cache the BIOS entry before signaling readiness to ARM9.
     * 先保存 BIOS 提供的入口，再通知 ARM9 已准备好切换模式。 */
    void (*enter)(void) = EnterAgbMode;

    BOOT_SHARED->arm7State = AGB_READY;
    while (VCOUNT != 200) {
    }
    enter();
}

