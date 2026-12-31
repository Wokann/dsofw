#include "nitro/mi.h"
#include "arm9/cache.h"
#include "game_patch.h"
#include "boot_info.h"
#include "boot_shared.h"
#include "dma.h"
#ifdef EXTEND_HOTPLUG
#include "menu_cards.h"
#endif

#define ARM9_IMAGE (&CARD_HEADER->arm9)
#define ARM7_IMAGE (&CARD_HEADER->arm7)
#define HEADER_COPY ((void *)0x023fe940)
#define POST_FLAG (*(volatile u16 *)0x04000300)
#define MAIN_RAM 0x02000000
#define STAGING 0x022c0000
#define STAGING_SIZE 0x40000
#define UI_RAM 0x02300000
#define WRAM 0x037f8000
#define WRAM_LIMIT 0x0380f000

enum {
    INIT_DEVICES = 2,
    WAIT_REQUEST,
    WAIT_SLOT1,
    WAIT_SLOT2,
    LOAD_UI,
    RUN_UI = 8
};

extern u8 UiBootZeroBytes[], UiBootZeroStart[];
void ClipMemoryRangeToBounds(struct ImageRange *image, u32 lower, u32 upper);
void ConstrainNdsHeaderImageLoadRanges(void);
int CheckSlot2Logo(void);
void InitSlot2Device(void);
void Arm9SwiCpuFastSet(const void *src, void *dst, u32 mode);
void CleanEntireDataCacheByIndex(void);
void Arm9SwiWaitByLoop(u32 count);
void InitCardPolling(void);

static inline void ClearMemory(void *addr, u32 size)
{
    volatile u32 zero = 0;

    MIi_CpuClearFast(zero, addr, size);
}

static inline int CardHeaderPresent(void)
{
    if (BOOT_FLAGS & BOOT_HAS_SLOT1)
        return 1;
    return 0;
}

void InitBootSharedState(const struct UiEntrypoints *entries)
{
    u32 zero;

    EXMEMCNT = 0x8000 | EXMEMCNT;
    EXMEMCNT &= ~0xc;
    EXMEMCNT &= ~0x10;
    SetWramBank(3);
    InvalidateDataCacheRange((const void *)STAGING, STAGING_SIZE);
    zero = 0;
#if FW_REGION == INTL && FW_INTL_VERSION == 6
    Arm9SwiCpuFastSet(&zero, (void *)BOOT_SHARED, 0x01000000 | (0x74 / sizeof(u32)));
#elif (FW_REGION == INTL && FW_INTL_VERSION != 6) || FW_REGION == IQUE || FW_REGION == KOR
    Arm9SwiCpuFastSet(&zero, (void *)BOOT_SHARED, 0x01000000 | (0x6c / sizeof(u32)));
#endif
    LaunchWork.entries = entries;
    BOOT_SHARED->arm9State = 1;
    ConstrainNdsHeaderImageLoadRanges();
    PublishBootInfo();
    struct BootScratch *scratch = SCRATCH;
    MI_CpuFill8(scratch->reserved, 0, sizeof(scratch->reserved));
    if (!SCRATCH->info.hasSerialDebugger)
        CARD_HEADER->control |= 0x00406000;
}

void ConstrainNdsHeaderImageLoadRanges(void)
{
    if (CardHeaderCrcMatches()) {
        /* Stage ARM7 images that overlap the UI or reside in WRAM.
         * ARM7 映像起点在界面区域或 WRAM 时，先保存原地址并暂存映像。 */
        if (ARM7_IMAGE->start >= WRAM) {
            ClipMemoryRangeToBounds(ARM7_IMAGE, WRAM, WRAM_LIMIT);
            BOOT_SHARED->originalArm7Address = ARM7_IMAGE->start;
            ARM7_IMAGE->start = STAGING;
        } else {
            ClipMemoryRangeToBounds(ARM7_IMAGE, MAIN_RAM, MAIN_LIMIT);
            if (ARM7_IMAGE->start >= UI_RAM) {
                BOOT_SHARED->originalArm7Address = ARM7_IMAGE->start;
                ARM7_IMAGE->start = STAGING;
                if (ARM7_IMAGE->length > STAGING_SIZE)
                    ARM7_IMAGE->length = STAGING_SIZE;
            } else {
                u32 end = ARM7_IMAGE->start + ARM7_IMAGE->length;
                if (end > UI_RAM)
                    ARM7_IMAGE->length -= end - UI_RAM;
            }
        }
    #if FW_REGION == INTL
        ClipMemoryRangeToBounds(ARM9_IMAGE, MAIN_RAM, STAGING);
    #elif FW_REGION == IQUE || FW_REGION == KOR
        ClipMemoryRangeToBounds(ARM9_IMAGE, MAIN_RAM, 0x02280000);
    #endif
    }
}

void ClipMemoryRangeToBounds(struct ImageRange *image, u32 lower, u32 upper)
{
    u32 start = image->start;
    u32 end = start + image->length;

    if (start < lower || start > upper) {
        image->length = 0;
        return;
    }
#ifdef EXTEND_HOTPLUG
    /* Clip wrapping menu loads too, without changing cold boot.
     * 菜单装载时长度回绕也按上界裁剪，冷启动沿用原判断。 */
    if (end > upper || (end < start && MenuCardsActive))
        image->length = upper - start;
#else
    if (end > upper)
        image->length -= end - upper;
#endif
}

int WaitForBootResources(void)
{
#if FW_REGION == INTL || FW_REGION == IQUE
    for (;;) {
        u32 flags = BOOT_FLAGS;

        Arm9SwiWaitByLoop(0x1000);
        if (flags & BOOT_RESOURCES_READY)
            break;
        if (flags & BOOT_RESOURCES_STAGED) {
        #if FW_REGION == INTL || defined(NTR)
            DecompressAndCheckP5();
        #elif FW_REGION == IQUE && defined(USG)
            LoadBootSettings();
        #endif
            Arm9OrSharedEventFlags(BOOT_RESOURCES_READY);
        }
    }
    #if FW_REGION == INTL && defined(USG)
        LoadBootSettings();
    #endif
#elif FW_REGION == KOR
    do {
        Arm9SwiWaitByLoop(0x1000);
    } while (!(BOOT_FLAGS & (BOOT_RESOURCES_READY | BOOT_RESOURCES_STAGED)));
    LoadBootSettings();
    Arm9OrSharedEventFlags(BOOT_RESOURCES_READY);
#endif
    BOOT_SHARED->arm9State = INIT_DEVICES;
    POST_FLAG |= 1;
    InitCardPolling();
#if (FW_REGION == INTL && FW_INTL_VERSION == 7) \
 || (FW_REGION == IQUE && FW_IQUE_VERSION == 2) \
 || FW_REGION == KOR
    ClassifyCardTrailer();
#endif
    CacheCardBanner();
    return 0;
}

int UpdateBootState(void)
{
    volatile struct BootShared *shared = BOOT_SHARED;
    u32 flags;

    switch (shared->arm9State) {
    case INIT_DEVICES:
    #ifdef NTR
        LoadBootSettings();
    #endif
        ApplyTouchCalibration();
        ApplyRtcAdjustment();
        flags = 0;
        if (CardHeaderCrcMatches()) {
            flags |= BOOT_HAS_SLOT1;
            if (!MatchesBiosLogo(CARD_HEADER->logo))
                flags |= BOOT_LOGO_ERROR;
        }
        if (CheckSlot2Logo()) {
            flags |= BOOT_HAS_SLOT2;
            SLOT2_IDENTITY->checkGameCode = 1;
        }
        ReadSlot2Identity();
        InitSlot2Device();
    #if FW_REGION == INTL || defined(NTR)
        Arm9OrSharedEventFlags(flags | BOOT_DEVICES_READY);
    #elif (FW_REGION == IQUE || FW_REGION == KOR) && defined(USG)
        Arm9OrSharedEventFlags(flags);
    #endif
        shared->arm9State = WAIT_REQUEST;
        break;

    case WAIT_REQUEST:
        if (!(BOOT_FLAGS & BOOT_REQUEST))
            break;
        if (BOOT_FLAGS & BOOT_SLOT1) {
            SendBootWord(3);
            shared->arm9State = WAIT_SLOT1;
        } else if (BOOT_FLAGS & BOOT_SLOT2) {
            shared->arm9State = WAIT_SLOT2;
        } else if (BOOT_FLAGS & (BOOT_SETTINGS | BOOT_PICTOCHAT | BOOT_DOWNLOAD)) {
            SendBootWord(6);
            shared->arm9State = LOAD_UI;
        }
        break;

    case WAIT_SLOT1:
        if (HasBootEvent(BOOT_SLOT1_READY)) {
            PrepareHandoff();
            return 1;
        }
        break;

    case WAIT_SLOT2:
        if (shared->arm7State == 2) {
            SendBootWord(4);
            LaunchSlot2();
        }
        break;

    case LOAD_UI:
        if (BOOT_FLAGS & BOOT_UI_STAGED) {
        #if FW_REGION == IQUE || FW_REGION == KOR
            VerifyStagedFirmware();
        #endif
            DecompressAndCheckP3P4();
            Arm9OrSharedEventFlags(BOOT_UI_READY);
            ClearMemory((void *)MAIN_RAM, UI_RAM - MAIN_RAM);
            /* The linker supplies the UI BSS size in bytes. CpuFastSet uses words.
             * 链接器给出界面 BSS 的字节数，CpuFastSet 按字计数。 */
            u32 size = (u32)UiBootZeroBytes;
            if (size) {
                u32 zero = 0;
                Arm9SwiCpuFastSet(&zero, UiBootZeroStart, ((size >> 2) & 0x1fffff) | 0x01000000);
            }
            CleanEntireDataCacheByIndex();
            SendBootWord(7);
            shared->arm9State = RUN_UI;
        }
        break;

    case RUN_UI:
        if (!(BOOT_FLAGS & BOOT_ARM7_READY) || !(BOOT_FLAGS & BOOT_UI_REQUEST))
            break;
        if (BOOT_FLAGS & BOOT_PICTOCHAT) {
            LaunchWork.entries->pictoChat();
        } else if (BOOT_FLAGS & BOOT_DOWNLOAD) {
            if (CardHeaderPresent()) {
                ARM7_IMAGE->start = BOOT_SHARED->originalArm7Address;
                MIi_CpuCopyFast(CARD_HEADER, HEADER_COPY, 0x160);
                ClearMemory(CARD_HEADER, 0x160);
            }
        #if (FW_REGION == IQUE || FW_REGION == KOR) && defined(USG)
            PATCH_MODE = 1;
        #endif
            LaunchWork.entries->downloadPlay();
            CleanEntireDataCacheByIndex();
            PrepareHandoff();
        } else if (BOOT_FLAGS & BOOT_SETTINGS) {
            LaunchWork.entries->settings();
        }
        return 1;
    }
    return 0;
}
