#include "nitro/mi.h"
#include "bus_lock.h"

int BusLocksInitialized;
void Arm9BusyWaitByLoop4(u32 cycles);
u32 Arm9DisableIrqReturnPriorMask(void);
u32 Arm9DisableIrqFiqReturnPriorMasks(void);
u32 Arm9RestoreIrqMask(u32 mask);
u32 Arm9RestoreIrqFiqMasks(u32 mask);
void WaitForBusLock(void);
int TryLockBus(u16 id, struct BusLock *lock, BusCallback acquire, int maskFiq);
int UnlockBus(u16 id, struct BusLock *lock, BusCallback release, int maskFiq);
int LockBus(u16 id, struct BusLock *lock, BusCallback acquire, int maskFiq);
int TryLockShared(u16 id, struct BusLock *lock, BusCallback acquire);
int UnlockShared(u16 id, struct BusLock *lock, BusCallback release);
int LockShared(u16 id, struct BusLock *lock, BusCallback acquire);
void GiveCardToArm9(void);
void GiveCardToArm7(void);
void GiveCartridgeToArm9(void);
void GiveCartridgeToArm7(void);

void InitBusLocks(void)
{
    struct BusLock *lock = INIT_LOCK;

    if (!BusLocksInitialized) {
        BusLocksInitialized = 1;
        lock->flag = 0;
        LockShared(0x7e, lock, 0);
        while (lock->extension)
            WaitForBusLock();
        ARM9_LOCK_IDS[0] = 0xffffffff;
        ARM9_LOCK_IDS[1] = 0xffff0000;
        {
            volatile u32 zero = 0;
            MIi_CpuClear32(zero, VRAM_LOCKS, 5 * sizeof(struct BusLock));
        }
        EXMEMCNT |= SLOT1_ARM7;
        EXMEMCNT |= SLOT2_ARM7;
        UnlockShared(0x7e, lock, 0);
        LockShared(0x7f, lock, 0);
    }
}

int LockBus(u16 id, struct BusLock *lock, BusCallback acquire, int maskFiq)
{
    int result;
    while ((result = TryLockBus(id, lock, acquire, maskFiq)) > 0)
        WaitForBusLock();
    return result;
}

int LockShared(u16 id, struct BusLock *lock, BusCallback acquire)
{
    return LockBus(id, lock, acquire, 0);
}

int UnlockBus(u16 id, struct BusLock *lock, BusCallback release, int maskFiq)
{
    u32 mask;

    if (id != lock->owner)
        return -2;
    if (maskFiq)
        mask = Arm9DisableIrqFiqReturnPriorMasks();
    else
        mask = Arm9DisableIrqReturnPriorMask();
    /* Release the flag last, after the bus is handed back. / 交还总线之后才释放锁。 */
    lock->owner = 0;
    if (release)
        release();
    lock->flag = 0;
    if (maskFiq)
        Arm9RestoreIrqFiqMasks(mask);
    else
        Arm9RestoreIrqMask(mask);
    return 0;
}

int UnlockShared(u16 id, struct BusLock *lock, BusCallback release)
{
    return UnlockBus(id, lock, release, 0);
}

int ReleaseSharedLock(u16 id, struct BusLock *lock, BusCallback release)
{
    return UnlockBus(id, lock, release, 0);
}

int TryLockBus(u16 id, struct BusLock *lock, BusCallback acquire, int maskFiq)
{
    u32 mask;
    int previous;

    if (maskFiq)
        mask = Arm9DisableIrqFiqReturnPriorMasks();
    else
        mask = Arm9DisableIrqReturnPriorMask();
    /* Publish the owner only after switching the bus. / 总线切换完成后才更新持有者。 */
    previous = MI_SwapWord(id, &lock->flag);
    if (!previous) {
        if (acquire)
            acquire();
        lock->owner = id;
    }
    if (maskFiq)
        Arm9RestoreIrqFiqMasks(mask);
    else
        Arm9RestoreIrqMask(mask);
    return previous;
}

int TryLockShared(u16 id, struct BusLock *lock, BusCallback acquire)
{
    return TryLockBus(id, lock, acquire, 0);
}

int LockCartridge(u16 id)
{
    return LockBus(id, CARTRIDGE_LOCK, GiveCartridgeToArm9, 1);
}

int UnlockCartridge(u16 id)
{
    return UnlockBus(id, CARTRIDGE_LOCK, GiveCartridgeToArm7, 1);
}

int TryLockCartridge(u16 id)
{
    return TryLockBus(id, CARTRIDGE_LOCK, GiveCartridgeToArm9, 1);
}

void GiveCartridgeToArm9(void)
{
    EXMEMCNT = EXMEMCNT & ~SLOT2_ARM7;
}

void GiveCartridgeToArm7(void)
{
    EXMEMCNT = EXMEMCNT | SLOT2_ARM7;
}

int LockCard(u16 id)
{
    return LockShared(id, CARD_LOCK, GiveCardToArm9);
}

int UnlockCard(u16 id)
{
    return UnlockShared(id, CARD_LOCK, GiveCardToArm7);
}

int TryLockCard(u16 id)
{
    return TryLockShared(id, CARD_LOCK, GiveCardToArm9);
}

void GiveCardToArm9(void)
{
    EXMEMCNT = EXMEMCNT & ~SLOT1_ARM7;
}

void GiveCardToArm7(void)
{
    EXMEMCNT = EXMEMCNT | SLOT1_ARM7;
}

u16 GetLockOwner(const struct BusLock *lock)
{
    return lock->owner;
}

void WaitForBusLock(void)
{
    Arm9BusyWaitByLoop4(0x1000);
}
