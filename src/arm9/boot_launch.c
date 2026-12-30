#include "nitro/mi.h"
#include "hardware/interrupt.h"
#include "hardware/ipc.h"
#include "hardware/math.h"
#include "types.h"
#include "arm9/cache.h"
#include "boot_info.h"
#include "boot_shared.h"
#include "user_settings.h"
#include "boot_events.h"
#include "dtcm.h"
#include "dma.h"
#if defined(EXTEND_HOTPLUG) || defined(EXTEND_PASSME)
#include "bus_lock.h"
#define SLOT1_ROMCTRL (*(volatile u32 *)0x040001a4)
#endif

#define IRQ_SYNC (1UL << 16)
extern u8 HandoffTarget[];

int LockShared(u16 id, struct BusLock *lock, BusCallback acquire);
int ReleaseSharedLock(u16 id, struct BusLock *lock, BusCallback release);
u32 Arm9SetIrqMask(u32 mask);
u32 ClearIrqFlags(u32 bits);
void Arm9SetIrqHandlers(u32 bits, void (*handler)(void));
#ifndef EXTEND_HOTPLUG
void WaitForCardId(void);
#endif
unsigned SetVBlankIrq(int enabled);
void WaitForIrq(int clear, u32 mask);
extern const u8 HandoffStart[], HandoffEnd[];

#define POWER_CONTROL (*(volatile u16 *)0x04000304)
#define VRAM_A ((void *)0x06800000)
#define OAM ((void *)0x07000000)
#define SUB_OAM ((void *)0x07000400)
#define PALETTE ((void *)0x05000000)
#define SUB_PALETTE ((void *)0x05000400)
#define MAIN_DISPLAY (*(volatile u32 *)0x04000000)
#define SUB_DISPLAY (*(volatile u32 *)0x04001000)
#define DISPLAY_STATUS (*(volatile u16 *)0x04000004)

extern u8 TransitionLoadEntry[];
#define ITCM_BASE ((void *)0x01ff8000)

void AddLcdcBanks(unsigned mask);
int SetBacklight(int screen, int enabled);
unsigned DisableMainBgBanks(void);
unsigned DisableMainObjBanks(void);
unsigned DisableSubBgBanks(void);
unsigned DisableSubObjBanks(void);
unsigned DisableVramGroup3(void);
unsigned DisableLcdcBanks(void);
void EnableMainDisplay(void);
void Arm9SwiCpuFastSet(const void *src, void *dst, u32 mode);

static inline void ClearMemory(void *addr, u32 length)
{
    volatile u32 zero = 0;

    MIi_CpuClearFast(zero, addr, length);
}

static void ClearDisplayBanks(void);
static void ClearLaunchHardware(void);
static void SignalLaunchSync(void);

void PollUiLaunch(void)
{
    u32 flags = BOOT_EVENTS->flags;

    /* Continue only once both programs are ready and their CRC passed.
     * 两段程序均已就绪且 CRC 正确时才继续。 */
    if (!(flags & BOOT_UI_CRC_ERROR) && (flags & BOOT_UI_READY))
        Arm9OrSharedEventFlags(BOOT_UI_REQUEST);
}

int RequestSlot1(void)
{
    if (!MatchesBiosLogo(CARD_HEADER->logo) || SCRATCH->info.secureDisable == 1) {
        Arm9OrSharedEventFlags(BOOT_LOGO_ERROR);
        return 0;
    }
    Arm9OrSharedEventFlags(BOOT_REQUEST | BOOT_SLOT1);
    return 1;
}

void RequestSlot2(void)
{
    Arm9OrSharedEventFlags(BOOT_REQUEST | BOOT_SLOT2);
}

void RequestPictoChat(void)
{
    Arm9OrSharedEventFlags(BOOT_REQUEST | BOOT_PICTOCHAT);
}

void RequestDownloadPlay(void)
{
    Arm9OrSharedEventFlags(BOOT_REQUEST | BOOT_DOWNLOAD);
}

void RequestSettings(void)
{
    Arm9OrSharedEventFlags(BOOT_REQUEST | BOOT_SETTINGS);
}

void Arm9OrSharedEventFlags(u32 flags)
{
    struct BootEvents *events = BOOT_EVENTS;

    LockShared(0x6e, &events->lock, 0);
    events->flags |= flags;
    ReleaseSharedLock(0x6e, &events->lock, 0);
}

#if defined(EXTEND_HOTPLUG) || defined(EXTEND_PASSME)
void UpdateCardFlags(u32 mask, u32 value)
{
    struct BootEvents *events = BOOT_EVENTS;
    LockShared(0x6e, &events->lock, 0);
    events->flags = (events->flags & ~mask) | value;
    ReleaseSharedLock(0x6e, &events->lock, 0);
}
#endif

static void SignalLaunchSync(void)
{
    GetDtcm()->irqFlags |= IRQ_SYNC;
}

#if (FW_REGION == INTL && FW_INTL_VERSION >= 4) || FW_REGION == IQUE || FW_REGION == KOR
    void CheckProgramEntries(void);
#endif

void PrepareHandoff(void)
{
    int i;

#if (FW_REGION == INTL && FW_INTL_VERSION >= 4) || FW_REGION == IQUE || FW_REGION == KOR
    CheckProgramEntries();
#endif
    /* FirmwareMainLoop returns to the copy at HandoffTarget.
     * 主循环返回时，执行复制到 HandoffTarget 的交接程序。 */
    MIi_CpuCopyFast(HandoffStart, HandoffTarget, HandoffEnd - HandoffStart);
    CleanDataCacheRange(HandoffStart, 0x200);
    for (i = 0; i <= 3; i++)
        StopDma(i);
#ifndef EXTEND_HOTPLUG
    WaitForCardId();
#else
    /* Normal game launch must never pulse Slot-1 reset on a later switch. */
    if (BOOT_FLAGS & BOOT_SLOT1)
        SLOT1_ROMCTRL = 0x20000000;
#endif
    ClearLaunchHardware();
    SetVBlankIrq(0);
    Arm9SetIrqHandlers(IRQ_SYNC, SignalLaunchSync);
    Arm9SetIrqMask(IRQ_SYNC);
    REG_IPCSYNC = 0x4f00;
    BOOT_SHARED->arm9State = 7;
    WaitForIrq(1, IRQ_SYNC);
    REG_IPCSYNC &= 0xf00;
    (void)REG_IME;
    REG_IME = 0;
    Arm9SetIrqMask(0);
    ClearIrqFlags(~0UL);
}

#if defined(EXTEND_PASSME) || (FW_REGION == INTL && FW_INTL_VERSION >= 4) || FW_REGION == IQUE || FW_REGION == KOR
void CheckProgramEntries(void)
{
    if (CARD_HEADER->arm9Entry < 0x02000000 || CARD_HEADER->arm9Entry >= 0x02280000 ||
        ((CARD_HEADER->arm7Entry < 0x02000000 || CARD_HEADER->arm7Entry >= MAIN_LIMIT) &&
         (CARD_HEADER->arm7Entry < 0x037f8000 || CARD_HEADER->arm7Entry >= 0x0380f000)))
        for (;;) {}
}
#endif

int HasBootEvent(u32 mask)
{
    return (BOOT_EVENTS->flags & mask) != 0;
}

static void ClearLaunchHardware(void)
{
    Arm9SetIrqMask(0);
    ClearIrqFlags(~0UL);
    AddLcdcBanks(0x1ff);
    ClearMemory(VRAM_A, 0xa4000);
    DisableLcdcBanks();
    ClearMemory(OAM, 0x400);
    ClearMemory(PALETTE, 0x400);
    ClearMemory(SUB_OAM, 0x400);
    ClearMemory(SUB_PALETTE, 0x400);
    ClearMemory((void *)0x04000008, 0x12c);
    ClearMemory((void *)&REG_DIVCNT, 0x40);
    ClearMemory((void *)&SUB_DISPLAY, 0x6e);

    REG_DIVCNT = 0;
    REG_DIV_NUMER_L = 0;
    REG_DIV_DENOM = 1;
    REG_IPCFIFOCNT = 0x4008;
    MAIN_DISPLAY = 0;
    DISPLAY_STATUS = 0;
}

#ifdef EXTEND_PASSME
extern u32 Slot2BootRequest;
void Slot2EnterArm9(u32 entry);
void Arm9WaitForInterrupt(void);
void CleanAndInvalidateEntireDataCacheByIndex(void);

/* The ARM7 idle loop accepts this request without a PXI launch callback.
 * Keep the firmware's Slot-1 ownership bit and physical card metadata. */
void LaunchSlot2Nds(void)
{
    u32 request = Slot2BootRequest;
    u32 left = SLOT2_WAIT_LIMIT;
    u32 entry = 0;
    int i;

    if (request == SLOT2_IMAGE_BOOT) {
        CheckProgramEntries();
        entry = CARD_HEADER->arm9Entry;
    }
    REG_IME = 0;
    for (i = 0; i < 4; ++i)
        StopDma(i);
    ClearLaunchHardware();
    SetVBlankIrq(0);
    REG_IPCFIFOCNT = 0x8008;
    REG_IPCFIFOCNT = 0;
    SetWramBank(3);
    POWER_CONTROL = 0x820f;
    /* Leave both displays blank until the Slot-2 program configures them. */
    REG_IPCSYNC = 0x0c00;
    BOOT_SHARED->arm9State = request;
    while (BOOT_SHARED->arm7State != request || (REG_IPCSYNC & 15) != 13) {
        if (!--left || (REG_IPCSYNC & 15) == 15) {
            REG_IPCSYNC = 0x0f00;
            for (;;)
                Arm9WaitForInterrupt();
        }
    }
    /* Keep Slot-1 on its current controller without pulsing card reset. */
    EXMEMCNT |= SLOT2_ARM7;
    (void)EXMEMCNT;
    CleanAndInvalidateEntireDataCacheByIndex();
    Slot2EnterArm9(entry);
    for (;;) {}
}
#endif

void LaunchSlot2(void)
{
    if (USER_SETTINGS->gbaOnTouchScreen && !BOOT_SHARED->settingsInvalid)
        SetBacklight(0, 0);
    else
        SetBacklight(1, 0);
    (void)REG_IME;
    REG_IME = 0;
    Arm9SetIrqMask(0);
    DisableMainBgBanks();
    DisableMainObjBanks();
    DisableSubBgBanks();
    DisableSubObjBanks();
    DisableVramGroup3();
    AddLcdcBanks(0x1ff);
    ClearMemory(VRAM_A, 0xa4000);
    DisableLcdcBanks();
    ClearDisplayBanks();
    EnableMainDisplay();
    POWER_CONTROL |= 2;
    POWER_CONTROL &= ~0x200;
    POWER_CONTROL &= ~12;
    if (USER_SETTINGS->gbaOnTouchScreen && !BOOT_SHARED->settingsInvalid)
        POWER_CONTROL &= ~0x8000;
    /* Replace the initial ITCM image before entering the GBA transition stub.
     * 用 GBA 切换代码覆盖 ITCM 开头，再跳入新入口。 */
    Arm9SwiCpuFastSet(TransitionLoadEntry, ITCM_BASE, 0x100);
    ((void (*)(void))ITCM_BASE)();
}

static void ClearDisplayBanks(void)
{
    AddLcdcBanks(3);
    ClearMemory(VRAM_A, 0x40000);
}
