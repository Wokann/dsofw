#include "types.h"
#include "system_work.h"

enum ArenaId {
    MAIN, MAIN_ARM7, MAIN_EXTENDED, ITCM, DTCM, SHARED, WRAM
};

extern u8 P345DecodeWorkspaceEnd[], ItcmRuntimeEnd[], DtcmRuntimeStart[], DtcmRuntimeEnd[];
extern u8 SystemStackSize[], IrqStackSize[], DtcmStackOffset[];
#ifdef EXTEND_BACKLIGHT5
extern u8 Arm9ResourceLimit[];
#endif

int ArenasInitialized;

void SetArenaLow(unsigned id, u8 *address);
void SetArenaHigh(unsigned id, u8 *address);
u8 *GetInitialArenaLow(unsigned id);
u8 *GetInitialArenaHigh(unsigned id);

#if FW_REGION == INTL && FW_INTL_VERSION < 3
static inline void InitArm9Arena(unsigned id)
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
static void InitArm9Arena(unsigned id)
#endif
{
    SetArenaHigh(id, GetInitialArenaHigh(id));
    SetArenaLow(id, GetInitialArenaLow(id));
}

void InitArenas(void)
{
    if (ArenasInitialized)
        return;
    ArenasInitialized = 1;
    InitArm9Arena(MAIN);
    SetArenaLow(MAIN_EXTENDED, 0);
    SetArenaHigh(MAIN_EXTENDED, 0);
    InitArm9Arena(ITCM);
    InitArm9Arena(DTCM);
    InitArm9Arena(SHARED);
    InitArm9Arena(WRAM);
}

void InitExtendedArena(void)
{
    /* Main RAM expansion is unused here. / 此处未启用扩展主内存。 */
}

u8 *GetInitialArenaHigh(unsigned id)
{
    switch (id) {
#ifdef EXTEND_BACKLIGHT5
    /* BIOS clears the final 32 KiB through its 0x027f8000 mirror. */
    case MAIN: return Arm9ResourceLimit;
#else
    case MAIN: return (u8 *)0x023c0000;
#endif
    case MAIN_EXTENDED: return 0;
    case ITCM: return (u8 *)0x02000000;
    case DTCM: {
        u8 *base = DtcmRuntimeStart;
        u8 *top = base + (u32)DtcmStackOffset - (u32)IrqStackSize;
        int size = (int)SystemStackSize;

        /* A negative size reserves space from the base. / 负值从 DTCM 起点预留空间。 */
        if (size == 0)
            return (u32)base >= (u32)DtcmRuntimeEnd ? base : DtcmRuntimeEnd;
        if (size < 0)
            return base - size;
        return top - size;
    }
    case SHARED: return (u8 *)0x027ff800;
    case WRAM: return (u8 *)0x037f8000;
    default: return 0;
    }
}

u8 *GetInitialArenaLow(unsigned id)
{
    switch (id) {
    case MAIN: return P345DecodeWorkspaceEnd;
    case MAIN_EXTENDED: return 0;
    case ITCM: return ItcmRuntimeEnd;
    case DTCM: return DtcmRuntimeEnd;
    case SHARED: return (u8 *)0x027ff000;
    case WRAM: return (u8 *)0x037f8000;
    default: return 0;
    }
}

void SetArenaHigh(unsigned id, u8 *address)
{
    SYSTEM_WORK->arenaHigh[id] = address;
}

void SetArenaLow(unsigned id, u8 *address)
{
    SYSTEM_WORK->arenaLow[id] = address;
}

void InitPxi(void);
void InitBusLocks(void);
void InitIrqWaitMask(void);
void InitExceptionHandler(void);
void SetWramBank(unsigned mode);
void InitVCountAlarms(void);
void InitThreads(void);
void InitSlot2Lock(void);
void InitPowerManagement(void);

void InitArm9System(void)
{
    InitArenas();
    InitPxi();
    InitBusLocks();
    InitExtendedArena();
    InitIrqWaitMask();
    InitExceptionHandler();
    SetWramBank(3);
    InitVCountAlarms();
    InitThreads();
    InitSlot2Lock();
    InitPowerManagement();
}
