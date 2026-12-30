#include "types.h"
#include "system_work.h"
#ifdef EXTEND_BACKLIGHT5
#include "boot_shared.h"
/* ARM9 owns the remaining main RAM. Keep the ARM7 mirror empty. */
#define MAIN_ARM7_BOUNDARY ((u8 *)(MAIN_LIMIT + 0x00400000))
#endif

enum ArenaId { MAIN_ARM7 = 1, SHARED_ARM7 = 7, PRIVATE_ARM7 = 8 };

extern u8 SharedWramEnd[], Arm7IrqStackSize[], Arm7SystemStackSize[];
#define PRIVATE_BASE ((u8 *)0x03800000)
#define STACK_TOP ((u8 *)0x0380ff80)

static int Arm7ArenasInitialized;

void Arm7SetArenaLow(unsigned id, u8 *address);
void Arm7SetArenaHigh(unsigned id, u8 *address);
u8 *Arm7GetInitialArenaLow(unsigned id);
u8 *Arm7GetInitialArenaHigh(unsigned id);

#if FW_REGION == INTL && FW_INTL_VERSION < 3
static inline
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
static
#endif
void InitArena(unsigned id)
{
    Arm7SetArenaHigh(id, Arm7GetInitialArenaHigh(id));
    Arm7SetArenaLow(id, Arm7GetInitialArenaLow(id));
}

void Arm7InitArenas(void)
{
    if (Arm7ArenasInitialized)
        return;
    Arm7ArenasInitialized = 1;
    InitArena(MAIN_ARM7);
    InitArena(SHARED_ARM7);
    InitArena(PRIVATE_ARM7);
}

u8 *Arm7GetArenaHigh(unsigned id)
{
    return SYSTEM_WORK->arenaHigh[id];
}

u8 *Arm7GetArenaLow(unsigned id)
{
    return SYSTEM_WORK->arenaLow[id];
}

u8 *Arm7GetInitialArenaHigh(unsigned id)
{
    switch (id) {
#ifdef EXTEND_BACKLIGHT5
    case MAIN_ARM7: return MAIN_ARM7_BOUNDARY;
#else
    case MAIN_ARM7: return (u8 *)0x027ff000;
#endif
    case SHARED_ARM7: return PRIVATE_BASE;
    case PRIVATE_ARM7: {
        u8 *top = STACK_TOP - (u32)Arm7IrqStackSize;
        int size = (int)Arm7SystemStackSize;

        if (size == 0)
            return PRIVATE_BASE;
        if (size < 0)
            return PRIVATE_BASE - size;
        return top - size;
    }
    default: return 0;
    }
}

u8 *Arm7GetInitialArenaLow(unsigned id)
{
    switch (id) {
#ifdef EXTEND_BACKLIGHT5
    case MAIN_ARM7: return MAIN_ARM7_BOUNDARY;
#else
    case MAIN_ARM7: return (u8 *)0x027c0000;
#endif
    case SHARED_ARM7: return (u32)SharedWramEnd > (u32)PRIVATE_BASE ? PRIVATE_BASE : SharedWramEnd;
    /* Keep the heap above the shared WRAM image. / 堆起点不能落在共享 WRAM 镜像内。 */
    case PRIVATE_ARM7: {
        u8 *base = PRIVATE_BASE;
        if ((u32)SharedWramEnd > (u32)base)
            base = SharedWramEnd;
        return base;
    }
    default: return 0;
    }
}

void Arm7SetArenaHigh(unsigned id, u8 *address)
{
    SYSTEM_WORK->arenaHigh[id] = address;
}

void Arm7SetArenaLow(unsigned id, u8 *address)
{
    SYSTEM_WORK->arenaLow[id] = address;
}

void Arm7InitPxi(void);
void Arm7InitBusLocks(void);
void Arm7InitIrq(void);
void Arm7InitTick(void);
void Arm7InitAlarms(void);
void Arm7InitThreads(void);
void Arm7InitLockId(void);

void Arm7InitServices(void)
{
    Arm7InitArenas();
    Arm7InitPxi();
    Arm7InitBusLocks();
    Arm7InitIrq();
    Arm7InitTick();
    Arm7InitAlarms();
    Arm7InitThreads();
    Arm7InitLockId();
}
