#include "slot2.h"
#ifdef EXTEND_HOTPLUG
#include "boot_info.h"
#include "slot2_device.h"
#include "menu_cards.h"
#endif

struct Slot2Access {
    volatile int alreadyOwned;
    u32 irqMask;
};

struct RomTiming {
    int first;
    int second;
};

static inline const volatile struct GbaHeader *GbaRom(void)
{
    return (const volatile struct GbaHeader *)0x08000000;
}

#define MODULE_ID (*(const volatile u16 *)0x0801fffe)

int Slot2Initialized;
struct {
    u16 reserved;
    u16 lockId;
} Slot2;

u32 Arm9DisableIrqReturnPriorMask(void);
u32 Arm9RestoreIrqMask(u32 mask);
void Arm9SwiWaitByLoop(u32 count);
void Arm9SwiCpuSet(const void *src, void *dst, u32 mode);

#if defined(EXTEND_HOTPLUG) || defined(EXTEND_PASSME)
static int TrySlot2Access(struct Slot2Access *access);
#endif
static void AllocateSlot2Lock(void);
#ifndef EXTEND_HOTPLUG
static void BeginSlot2Access(u16 id, struct Slot2Access *access);
#endif
static void EndSlot2Access(u16 id, const struct Slot2Access *access);
static void SetProbeTiming(struct RomTiming *timing);
static void RestoreRomTiming(const volatile struct RomTiming *timing);
int IsSlot2Present(void);
int MatchesSlot2Module(u8 mask);

void InitSlot2Lock(void)
{
    if (Slot2Initialized)
        return;
    Slot2Initialized = 1;
    AllocateSlot2Lock();
}

static void AllocateSlot2Lock(void)
{
    u32 zero = 0;

    Arm9SwiCpuSet(&zero, &Slot2, 0x05000001);
    Slot2.lockId = AllocateLockId();
}

int IsSlot2ModulePresent(u8 mask)
{
#ifdef EXTEND_HOTPLUG
    struct Slot2Access access;
    struct RomTiming timing;
    const volatile struct GbaHeader *live = GbaRom();
    const struct Slot2Identity *cart = BootCartridge();
    int same;
    /* Check again under the motor lock before a write, even for the same ID.
     * 驱动写入前在锁内复核设备，避免把旧振动指令发送给新卡。 */
    if (cart->removed || !MatchesSlot2Module(mask) || !TrySlot2Access(&access))
        return 0;
    SetProbeTiming(&timing);
    same = SameSlot2Tail(live, &LaunchWork.gba) && live->moduleId == cart->module.id &&
           (live->fixed == 0x96 || MODULE_ID == cart->module.id);
    RestoreRomTiming(&timing);
    EndSlot2Access(Slot2.lockId, &access);
    return same;
#else
    return IsSlot2Present() && MatchesSlot2Module(mask);
#endif
}

int MatchesSlot2Module(u8 mask)
{
    int match = 0;

    if (BootCartridge()->module.id != 0xffff && BootCartridge()->module.id) {
        int bits = ~BootCartridge()->module.bytes[0];
        if (bits & mask)
            match = 1;
    }
    return match;
}

int WasSlot2Removed(void)
{
    if (BootCartridge()->module.id == 0xffff)
        return 0;
    if (!BootCartridge()->removed)
        IsSlot2Present();
    return BootCartridge()->removed;
}

int IsSlot2Present(void)
{
    struct Slot2Access access;
    struct RomTiming timing;
    int present = 1;
    u8 fixed;
    struct Slot2Identity *cart = BootCartridge();

    if (cart->module.id == 0xffff)
        return 0;
    if (cart->removed == 1)
        return 0;

#ifdef EXTEND_HOTPLUG
    while (!TrySlot2Access(&access)) {
        if (MenuCardsActive)
            return 0;
        Arm9SwiWaitByLoop(1);
    }
#else
    BeginSlot2Access(Slot2.lockId, &access);
#endif
    SetProbeTiming(&timing);
    /* GBA headers carry the ID at 0xbe. Other modules expose it at 0x1fffe.
     * GBA 卡头的 ID 在 0xbe，其他模块从 0x1fffe 读取。 */
    fixed = GbaRom()->fixed;
    if ((fixed == 0x96 && cart->module.id != GbaRom()->moduleId) ||
        (fixed != 0x96 && cart->module.id != MODULE_ID) ||
        (cart->gameCode != GbaRom()->gameCode && cart->checkGameCode)) {
        /* Latch removal even if a matching cartridge is reinserted. / 拔卡标志置位后不再重新探测。 */
    #if FW_REGION == INTL && FW_INTL_VERSION < 3
        cart->removed = 1;
    #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
        enum { FLAGS = 5, REMOVED = 1 << 1 };
        u8 *identity = (u8 *)BootCartridge();
        identity[FLAGS] = identity[FLAGS] | REMOVED;
    #endif

        present = 0;
    }
    RestoreRomTiming(&timing);
    EndSlot2Access(Slot2.lockId, &access);
    return present;
}

#ifdef EXTEND_PASSME
/* Limit IRQ masking to one short bus transaction even for large images. */
int ReadSlot2Bytes(u32 offset, void *buffer, u32 bytes)
{
    u16 *dst = buffer;
    const volatile u16 *src = (const volatile u16 *)(0x08000000 + offset);
    struct Slot2Access access;
    struct RomTiming timing;

    while (bytes >= 2) {
        unsigned count = bytes > 512 ? 256 : bytes / 2;
        bytes -= count * 2;
        if (!TrySlot2Access(&access))
            return 0;
        SetProbeTiming(&timing);
        while (count--)
            *dst++ = *src++;
        RestoreRomTiming(&timing);
        EndSlot2Access(Slot2.lockId, &access);
    }
    return 1;
}

#endif

#if defined(EXTEND_HOTPLUG) || defined(EXTEND_PASSME)
/* Never wait for the other CPU while polling the menu.
 * 菜单采样遇到总线忙时留到下一帧。 */
static int TrySlot2Access(struct Slot2Access *access)
{
    access->irqMask = Arm9DisableIrqReturnPriorMask();
    access->alreadyOwned = GetLockOwner(CARTRIDGE_LOCK) & 0x40;
    if (access->alreadyOwned || !TryLockCartridge(Slot2.lockId))
        return 1;
    Arm9RestoreIrqMask(access->irqMask);
    return 0;
}

/* Sample without changing the boot identity while contacts settle.
 * 触点稳定之前只采样，不更新共享卡带身份。 */
int SampleSlot2Header(struct GbaHeader *dst)
{
    struct Slot2Access access;
    struct RomTiming timing;
    const volatile u16 *src = (const volatile u16 *)GbaRom();
    int i, present = 0;

    if (!TrySlot2Access(&access))
        return -1;
    SetProbeTiming(&timing);
    if (GbaRom()->fixed == 0x96) {
        for (i = 0; i < sizeof(*dst) / 2; i++)
            ((u16 *)dst)[i] = src[i];
        present = dst->fixed == 0x96;
    } else {
        /* Match the boot identity at BE against the module's live ID.
         * 非 GBA 模块只读取冷启动使用的末尾 0x40 字节。 */
        u16 id = MODULE_ID;
        if (id != 0xffff && id == GbaRom()->moduleId) {
            for (i = 0; i < 0x80 / 2; i++)
                ((u16 *)dst)[i] = 0;
            for (; i < sizeof(*dst) / 2; i++)
                ((u16 *)dst)[i] = src[i];
            present = dst->fixed != 0x96 && dst->moduleId == id && MODULE_ID == id;
        } else {
            /* Unknown board: reject constant and address-echo open bus reads.
             * 未知扩展卡需排除空总线的固定值和地址回显。 */
            u16 *words = (u16 *)dst;
            for (i = 0; i < 16; ++i)
                words[i] = src[i];
            for (i = 1; i < 16; ++i)
                if (words[i] != words[0] && words[i] != (u16)(words[0] + i)) {
                    for (i = 16; i < sizeof(*dst) / 2; ++i)
                        words[i] = src[i];
                    present = 2;
                    break;
                }
        }
    }
    RestoreRomTiming(&timing);
    EndSlot2Access(Slot2.lockId, &access);
    return present;
}
#endif

static void SetProbeTiming(struct RomTiming *timing)
{
    timing->first = (EXMEMCNT & 0xc) >> 2;
    timing->second = (EXMEMCNT & 0x10) >> 4;
    EXMEMCNT = (EXMEMCNT & ~0xc) | 0xc;
    EXMEMCNT = EXMEMCNT & ~0x10;
}

static void RestoreRomTiming(const volatile struct RomTiming *timing)
{
    int first = timing->first;
    int second;

    EXMEMCNT = (EXMEMCNT & ~0xc) | (first << 2);
    second = timing->second;
    EXMEMCNT = (EXMEMCNT & ~0x10) | (second << 4);
}

#ifdef EXTEND_HOTPLUG
void TryVibrationLock(int *id)
{
    if (TryLockCartridge(*id)) {
        FreeLockId(*id);
        *id = -1;
    }
}
#else
static void BeginSlot2Access(u16 id, struct Slot2Access *access)
{
    for (;;) {
        access->irqMask = Arm9DisableIrqReturnPriorMask();
        access->alreadyOwned = GetLockOwner(CARTRIDGE_LOCK) & 0x40;
        if (access->alreadyOwned || TryLockCartridge(id) == 0)
            break;
        Arm9RestoreIrqMask(access->irqMask);
        Arm9SwiWaitByLoop(1);
    }
}

#endif

static void EndSlot2Access(u16 id, const struct Slot2Access *access)
{
    if (!access->alreadyOwned)
        ReleaseCartridge(id);
    Arm9RestoreIrqMask(access->irqMask);
}
