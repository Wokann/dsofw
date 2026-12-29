#include "hardware/interrupt.h"
#include "boot_transfer.h"
#include "boot_info.h"
#include "spi.h"
#ifdef EXTEND_PASSME
#include "radio_boot.h"
#endif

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

#ifdef EXTEND_PASSME
void Slot2EnterArm7(u32 entry);

static int Slot2ProbeMatches(void)
{
    volatile u16 *bus = (volatile u16 *)0x04000204;
    const volatile u32 *rom = (const volatile u32 *)0x08000000;
    const volatile u32 *probe = (const volatile u32 *)SLOT2_WORK_ADDRESS;
    u16 savedBus = *bus;
    u32 i;

    if (!(savedBus & 0x80))
        return 0;
    *bus = (savedBus & ~0x10) | 0x0c;
    for (i = 0; i < SLOT2_PROBE_BYTES / 4; ++i)
        if (rom[i] != probe[i])
            break;
    *bus = savedBus;
    return i == SLOT2_PROBE_BYTES / 4;
}

/* The menu still owns the launch decision. Do not stop any service here. */
void TestSlot2Arm7(u32 request)
{
    u32 prior = BOOT_SHARED->arm7State;
    u32 left = SLOT2_WAIT_LIMIT;
    int ok = request == SLOT2_TEST_IMAGE || Slot2ProbeMatches();

    BOOT_SHARED->arm7State = ok ? SLOT2_TEST_OK : SLOT2_TEST_FAILED;
    while (BOOT_SHARED->arm9State == request && --left) {}
    BOOT_SHARED->arm7State = prior;
}

void Arm7HaltUntilReset(void);

void LaunchSlot2Arm7(u32 request)
{
    volatile u32 *timers = (volatile u32 *)0x04000100;
    volatile u32 *sound = (volatile u32 *)0x04000400;
    u32 entry, i, left;

    REG_IME = 0;
    Arm7SetIrqMask(0);
    for (i = 0; i < 4; ++i) {
        Arm7StopDma(i);
        ((volatile u32 *)0x040000b0)[3 * i] = 0;
        ((volatile u32 *)0x040000b0)[3 * i + 1] = 0;
        timers[i] = 0;
    }
    *(volatile u16 *)0x04000508 = 0;
    *(volatile u16 *)0x04000500 = 0;
    for (i = 0; i < 64; ++i)
        sound[i] = 0;
    for (i = 0; i < 4; ++i)
        ((volatile u32 *)0x04000510)[i] = 0;
    DISPSTAT = 0;
    left = SLOT2_WAIT_LIMIT;
    while (SPI_CONTROL & SPI_BUSY)
        if (!--left)
            goto failed;
    SPI_CONTROL = 0;
    REG_IPCFIFOCNT = 0x8008;
    REG_IPCFIFOCNT = 0;
    POWER_CONTROL = 1;
    Arm7ClearIrqFlags(~0);
    REG_IPCSYNC = 0x0d00;
    BOOT_SHARED->arm7State = request;
    /* Only ARM9's final, stackless code can publish phase E. */
    left = SLOT2_WAIT_LIMIT;
    while ((REG_IPCSYNC & 15) != 14)
        if (!--left || (REG_IPCSYNC & 15) == 15)
            goto failed;
    if (request == SLOT2_CARD_BOOT) {
        if (!Slot2ProbeMatches())
            goto failed;
        entry = 0x08000000;
        CARD_HEADER->arm7Entry = entry;
        /* Probe consumed. Keep both the Slot-1 game and its staged ARM7. */
        ClearWords((void *)SLOT2_WORK_ADDRESS, (SLOT2_STAGE_BASE - SLOT2_WORK_ADDRESS) / 4);
    } else {
        entry = CARD_HEADER->arm7Entry;
        /* The raw tail still executes below the UI. ARM7 may now reclaim
         * all of P1; the staged image is copied after WRAM cleanup. */
        ClearWords((void *)0x02280220, (SLOT2_STAGE_BASE - 0x02280220) / 4);
        ClearWords((void *)SLOT2_STAGE_END, (0x023ff000 - SLOT2_STAGE_END) / 4);
    }
    Slot2EnterArm7(entry);
failed:
    REG_IPCSYNC = 0x0f00;
    Arm7HaltUntilReset();
}
#endif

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

