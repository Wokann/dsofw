#include "bus_lock.h"

static int Arm7LocksInitialized;
void Arm7WaitForBusLock(void);
u32 Arm7DisableIrq(void);
u32 Arm7RestoreIrq(u32 mask);
u32 Arm7DisableIrqFiq(void);
u32 Arm7RestoreIrqFiq(u32 mask);
int Arm7TryLockBus(u16 id, struct BusLock *lock, BusCallback acquire, int maskFiq);

void IgnoreSoundDiagnostic(const char *message)
{
}

void Arm7InitBusLocks(void)
{
    struct BusLock *lock = INIT_LOCK;

    if (Arm7LocksInitialized)
        return;
    Arm7LocksInitialized = 1;
    /* Acknowledge ARM9 after the ARM7 lock IDs are ready.
     * ARM7 先等待 ARM9 就绪，初始化锁编号后再写回应答。 */
    lock->extension = 0;
    while (lock->owner != 0x7f)
        Arm7WaitForBusLock();
    ARM7_LOCK_IDS[0] = 0xffffffff;
    ARM7_LOCK_IDS[1] = 0xffff0000;
    lock->extension = 0xbf;
}

int Arm7LockBus(u16 id, struct BusLock *lock, BusCallback acquire, int maskFiq)
{
    int result;
    while ((result = Arm7TryLockBus(id, lock, acquire, maskFiq)) > 0)
        Arm7WaitForBusLock();
    return result;
}

int Arm7LockShared(u16 id, struct BusLock *lock, BusCallback acquire)
{
    return Arm7LockBus(id, lock, acquire, 0);
}

int Arm7UnlockBus(u16 id, struct BusLock *lock, BusCallback release, int maskFiq)
{
    u32 mask;

    if (id != lock->owner)
        return -2;
    if (maskFiq)
        mask = Arm7DisableIrqFiq();
    else
        mask = Arm7DisableIrq();
    /* Release the flag last, after the bus is handed back. / 交还总线之后才释放锁。 */
    lock->owner = 0;
    if (release)
        release();
    lock->flag = 0;
    if (maskFiq)
        Arm7RestoreIrqFiq(mask);
    else
        Arm7RestoreIrq(mask);
    return 0;
}

int Arm7ReleaseSharedLock(u16 id, struct BusLock *lock, BusCallback release)
{
    return Arm7UnlockBus(id, lock, release, 0);
}

int Arm7UnlockShared(u16 id, struct BusLock *lock, BusCallback release)
{
    return Arm7UnlockBus(id, lock, release, 0);
}
