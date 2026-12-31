#ifndef SLOT2_DEVICE_H
#define SLOT2_DEVICE_H

#include "slot2.h"

#define SLOT2_SAMPLE ((const volatile u16 *)0x08000180)
#define SLOT2_STATUS (*(volatile short *)0x08010420)
#define SLOT2_CONTROL (*(volatile u16 *)0x0801040a)
#define SLOT2_TRIES 25

void Arm9SwiWaitByLoop(u32 count);
u32 Arm9DisableIrqReturnPriorMask(void);
u32 Arm9RestoreIrqMask(u32 mask);

extern const u16 Slot2Sample[16];

#if defined(EXTEND_HOTPLUG) || defined(EXTEND_PASSME)
/* Cold boot preserves only 0x80..0xBF. Read Slot-2 in halfwords.
 * 冷启动只保存卡头末尾 64 字节，实卡按半字读取。 */
static inline int SameSlot2Tail(const volatile struct GbaHeader *live, const struct GbaHeader *saved)
{
    const volatile u16 *a = (const volatile u16 *)live;
    const u16 *b = (const u16 *)saved;
    unsigned i;
    for (i = 0x80 / 2; i < sizeof(*saved) / 2; ++i)
        if (a[i] != b[i])
            return 0;
    return 1;
}
#endif

/* Caller owns Slot-2 and has checked the board signature.
 * 仅在已锁定总线并确认设备特征后调用。 */
static inline void ConfigureSlot2Device(void)
{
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

#endif
