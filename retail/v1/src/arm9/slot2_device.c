#include "slot2.h"

#define SLOT2_SAMPLE ((const volatile u16 *)0x08000180)
#define SLOT2_STATUS (*(volatile short *)0x08010420)
#define SLOT2_CONTROL (*(volatile u16 *)0x0801040a)
#define SLOT2_TRIES 25

void Arm9SwiWaitByLoop(u32 count);
u32 Arm9DisableIrqReturnPriorMask(void);
u32 Arm9RestoreIrqMask(u32 mask);

/* Compared as halfwords before the launch code replaces this part of ITCM.
 * 启动代码覆盖这段 ITCM 前，先按半字与 Slot-2 内容比较。 */
const u16 Slot2Sample[16] = {
    0x6902, 0xe3a0, 0x7403, 0xe3a0, 0x0068, 0xe59f, 0x1009, 0xe3a0,
    0x10b0, 0xe1c0, 0x10b0, 0xe1d0, 0x1009, 0xe251, 0xfff9, 0x1aff
};

static int MatchesSlot2Sample(void);

void InitSlot2Device(void)
{
    u16 id = AllocateLockId();

    LockCartridge(id);
    if (MatchesSlot2Sample()) {
        u32 prior = Arm9DisableIrqReturnPriorMask();
        int i;

        Arm9SwiWaitByLoop(1);
        for (i = 0; i < SLOT2_TRIES; i++) {
            SLOT2_STATUS = 11;
            Arm9SwiWaitByLoop(1);
            if (SLOT2_STATUS == 11)
                break;
        }
        for (i = 0; i < SLOT2_TRIES; i++) {
            Arm9SwiWaitByLoop(1);
            if ((SLOT2_STATUS & 0x4000) == 0x4000)
                break;
        }
        SLOT2_CONTROL = 0x400;
        for (i = 0; i < SLOT2_TRIES; i++) {
            Arm9SwiWaitByLoop(1);
            if (!(SLOT2_STATUS & 1))
                break;
        }
        Arm9RestoreIrqMask(prior);
    }
    ReleaseCartridge(id);
    FreeLockId(id);
}

static int MatchesSlot2Sample(void)
{
    struct Slot2Identity *info = BootCartridge();
    u32 i;

    if (info->checkGameCode && !info->module.id && info->makerCode == 0x3130 && !info->gameCode) {
        for (i = 0; i < 16; i++)
            if (Slot2Sample[i] != SLOT2_SAMPLE[i])
                return 0;
        return 1;
    }
    return 0;
}
