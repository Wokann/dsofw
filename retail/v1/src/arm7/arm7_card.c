#include "bus_lock.h"

void Arm7WaitCycles(unsigned cycles);
u32 Arm7DisableIrq(void);
u32 Arm7RestoreIrq(u32 mask);
u32 Arm7DisableIrqFiq(void);
u32 Arm7RestoreIrqFiq(u32 mask);
u32 Arm7SwapLock(u32 value, volatile u32 *flag);
int Arm7LockShared(u16 id, struct BusLock *lock, BusCallback acquire);
int Arm7ReleaseSharedLock(u16 id, struct BusLock *lock, BusCallback release);
void Arm7ReleaseCardBus(void);
void Arm7AcquireCardBus(void);

int Arm7TryLockBus(u16 id, struct BusLock *lock, BusCallback acquire, int maskFiq)
{
    u32 mask;
    int previous;

    if (maskFiq)
        mask = Arm7DisableIrqFiq();
    else
        mask = Arm7DisableIrq();
    /* Publish the owner only after the acquire callback has run.
     * 成功取得锁后先调用回调，再写入持有者编号。 */
    previous = Arm7SwapLock(id, &lock->flag);
    if (!previous) {
        if (acquire)
            acquire();
        lock->owner = id;
    }
    if (maskFiq)
        Arm7RestoreIrqFiq(mask);
    else
        Arm7RestoreIrq(mask);
    return previous;
}

int Arm7LockCard(u16 id)
{
    return Arm7LockShared(id, CARD_LOCK, Arm7AcquireCardBus);
}

int Arm7UnlockCard(u16 id)
{
    return Arm7ReleaseSharedLock(id, CARD_LOCK, Arm7ReleaseCardBus);
}

/* Only ARM9 changes bus ownership. Both callbacks still have distinct addresses.
 * 总线归属由 ARM9 切换，ARM7 仍向加锁和解锁过程分别传入空回调。 */
void Arm7AcquireCardBus(void)
{
}

void Arm7ReleaseCardBus(void)
{
}

void Arm7WaitForBusLock(void)
{
    Arm7WaitCycles(0x1000);
}
