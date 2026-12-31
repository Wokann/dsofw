#include "bus_lock.h"

#define RUMBLE_MOTOR (*(volatile u16 *)0x08000004)
#define RUMBLE_MODULE 1

extern const char VibBuildIdentifier[20];

void InitSlot2Lock(void);
int MatchesSlot2Module(unsigned char mask);
int IsSlot2ModulePresent(unsigned char mask);
int IsVibrationModulePresent(void);

#ifdef EXTEND_HOTPLUG
void TryVibrationLock(int *id);
#endif

static int AcquireVibrationLock(void)
{
    int id = AllocateLockId();
    if (id == -3)
        return -1;
#ifdef EXTEND_HOTPLUG
    TryVibrationLock(&id);
    return id;
#else
    LockCartridge(id);
    return id;
#endif
}

static int ReleaseVibrationLock(u16 id)
{
    int result = UnlockCartridge(id);
    FreeLockId(id);
    return result == -2 ? -2 : 0;
}

static void WriteMotor(u16 enabled)
{
    if (IsVibrationModulePresent() == 1)
        RUMBLE_MOTOR = enabled & 1;
}

void InitVibrationDriver(void)
{
    unsigned i;
    for (i = 0; i < sizeof(VibBuildIdentifier) - 1; i++)
        (void)((const volatile signed char *)VibBuildIdentifier)[i];
    InitSlot2Lock();
    MatchesSlot2Module(RUMBLE_MODULE);
}

int SetVibrationMotor(u16 enabled)
{
    int id;
    if (!IsVibrationModulePresent())
        return -3;
    id = AcquireVibrationLock();
    if (id == -1)
        return -1;
    WriteMotor(enabled);
    return ReleaseVibrationLock(id) == -2 ? -2 : 0;
}

int IsVibrationModulePresent(void)
{
    return IsSlot2ModulePresent(RUMBLE_MODULE);
}
