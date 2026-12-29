#include "bus_lock.h"

struct LockState {
    u16 unknown;
    u16 lockId;
};

static struct LockState Arm7LockState;

void Arm7SwiCpuSet(const void *src, void *dst, u32 control);
int GetArm7LockId(void);

void InitBusOwner(void)
{
    u32 zero = 0;

    /* CpuSet fills the entire record with a single zero word.
     * CpuSet 用一个零字清空整条记录。 */
    Arm7SwiCpuSet(&zero, &Arm7LockState, (1 << 26) | (1 << 24) | 1);
    Arm7LockState.lockId = (u16)GetArm7LockId();
}
