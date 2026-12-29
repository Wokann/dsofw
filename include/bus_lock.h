#ifndef BUS_LOCK_H
#define BUS_LOCK_H

#include "types.h"

typedef void (*BusCallback)(void);

struct BusLock {
    volatile u32 flag;
    volatile u16 owner;
    volatile u16 extension;
};

#define EXMEMCNT (*(volatile u16 *)0x04000204)
#define SLOT1_ARM7 0x0800
#define SLOT2_ARM7 0x0080
#define ARM9_LOCK_IDS ((volatile u32 *)0x027fffb0)
#define ARM7_LOCK_IDS ((volatile u32 *)0x027fffb8)
#define VRAM_LOCKS ((struct BusLock *)0x027fffc0)
#define CARD_LOCK ((struct BusLock *)0x027fffe0)
#define CARTRIDGE_LOCK ((struct BusLock *)0x027fffe8)
#define INIT_LOCK ((struct BusLock *)0x027ffff0)

u16 GetLockOwner(const struct BusLock *lock);
int LockCard(u16 id);
int TryLockCard(u16 id);
int UnlockCard(u16 id);
int ReleaseCard(u16 id);
int LockCartridge(u16 id);
int TryLockCartridge(u16 id);
int UnlockCartridge(u16 id);
int ReleaseCartridge(u16 id);
int AllocateLockId(void);
void FreeLockId(u16 id);

#endif
