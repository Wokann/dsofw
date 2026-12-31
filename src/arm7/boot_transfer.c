#include "boot_transfer.h"
#include "boot_info.h"
#include "rtc_device.h"
#include "spi.h"
#include "boot_events.h"
#ifdef COMPACT_256
#include "compact_layout.h"
#endif
#ifdef EXTEND_HOTPLUG
#include "menu_card_io.h"
#endif

#define IRQ_FLAGS (*(volatile u32 *)0x0380fff8)
#define STAGING ((u8 *)0x022c0000)
#define MAIN_LOW 0x02010000
#define MAIN_HIGH 0x02300000


extern u8 WirelessImageStart[];
extern int PmicReady;

#if FW_REGION == INTL && FW_INTL_VERSION < 3
    enum { BootSpiLockId = 0xab };
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    extern u32 BootSpiLockId;
#endif

void UpdateLedPattern(void);
int Arm7LockShared(u16 id, struct BusLock *lock, BusCallback acquire);
int Arm7UnlockShared(u16 id, struct BusLock *lock, BusCallback release);

void Arm7OrSharedEventFlags(u32 flags)
{
    struct BootEvents *events = BOOT_EVENTS;

    Arm7LockShared(0xae, &events->lock, 0);
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    events->flags |= flags;
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    events->flags = (u32)(events->flags | flags);
#endif
    Arm7UnlockShared(0xae, &events->lock, 0);
}

void ReceiveBootRequest(u32 tag, u32 data, int error)
{
#ifdef EXTEND_HOTPLUG
    u32 address = data & ~31UL;
    if (!error && address >= MENU_IO_MIN && address <= MENU_IO_LIMIT - sizeof(struct MenuCardRead)) {
        ServeMenuCardRead((volatile struct MenuCardRead *)address, data & 31);
        return;
    }
#endif
    if (data == 3)
        PendingBootState = START_PROGRAM;
    else if (data == 6)
        PendingBootState = STAGE_UI;
    else if (data == 4)
        PendingBootState = ENTER_AGB;
    else if (data == 7)
        PendingBootState = START_WIRELESS;
}

void PxiChannel1UserCallback(void)
{
    PendingBootState = START_PROGRAM;
}

void HandleBootVBlank(void)
{
    if (PmicReady)
        UpdateLedPattern();
    IRQ_FLAGS |= 1;
}

void RunTransferRequestServiceLoop(void *arg)
{
    for (;;) {
        LockSpi(BootSpiLockId);
        if (BootRead.compressed) {
            /* Discard the low two bits, then reread the stream from its start.
             * 长度字段低两位不计入大小，读完整流时仍从原偏移开始。 */
            BootRead.size = 0;
            Arm7ReadFlash(BootRead.offset, 3, (u8 *)&BootRead.size);
            BootRead.size >>= 2;
        #if (FW_REGION == INTL && FW_INTL_VERSION >= 4) || FW_REGION == IQUE || FW_REGION == KOR
            if (BootRead.size > BootRead.capacity)
                for (;;) {}
        #endif
            Arm7ReadFlash(BootRead.offset, BootRead.size, BootRead.dst);
        } else {
            Arm7ReadFlash(BootRead.offset, BootRead.size, BootRead.dst);
        }
        UnlockSpi(BootSpiLockId);
        Arm7SleepThread(0);
    }
}

#if FW_REGION == INTL && FW_INTL_VERSION < 4
void SubmitTransferRequest(u32 offset, void *dst, u32 size, int compressed)
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 4) || FW_REGION == IQUE || FW_REGION == KOR
void SubmitTransferRequest(u32 offset, void *dst, u32 size, u32 capacity, int compressed)
#endif
{
    BootRead.compressed = compressed;
    BootRead.offset = offset;
    BootRead.dst = dst;
    BootRead.size = size;
#if (FW_REGION == INTL && FW_INTL_VERSION >= 4) || FW_REGION == IQUE || FW_REGION == KOR
    BootRead.capacity = capacity;
#endif
    Arm7WakeThread(&Transfer.thread);
}

void ResetBootAlarms(void)
{
    volatile struct Status2 status;

    ReadRtcStatus2(&status);
    status.mode = 4;
    status.alarm2 = 1;
    WriteRtcStatus2(&status);
    WriteRtcAlarm1(EmptyAlarm);
    WriteRtcAlarm2(EmptyAlarm);
    status.mode = 0;
    status.alarm2 = 0;
    WriteRtcStatus2(&status);
}

static inline void ClearWords(void *dst, u32 words)
{
    u32 zero = 0;
    Arm7SwiCpuFastSet(&zero, dst, 0x01000000 | (words & 0x1fffff));
}

static inline void ClearRange(u32 start, u32 size)
{
    if (size)
        ClearWords((void *)start, size >> 2);
}

void ClearMainRamOutsideArm9Image(void)
{
    void *base = (void *)MAIN_LOW;
    u32 low = (u32)base;
    u32 start = CARD_HEADER->arm9.start;
    u32 end;

#ifdef COMPACT_256
    /* StartCard skips the prefix already loaded by the BIOS. Restore it before
     * clearing the decoder workspace. / 冷启动不会重读首段，清理工作区前先还原。 */
    if (COMPACT_CARD_RANGE(start) && CARD_HEADER->arm9Offset < 0x8000)
        Arm7SwiCpuFastSet(COMPACT_CARD_SAVE, (void *)start, COMPACT_CARD_BYTES / 4);
#endif
    if (start > low)
        ClearRange(low, start - low);
    end = CARD_HEADER->arm9.start + CARD_HEADER->arm9.length;
    if (end < MAIN_HIGH)
        ClearRange(end, MAIN_HIGH - end);
}

#ifdef EXTEND_HOTPLUG
void ClearHotplugGameMemory(void)
{
    /* The extend UI starts at 0x02280220. Keep it and the radio workspace. */
    ClearRange(0x02000000, 0x280000);
    ClearRange((u32)STAGING, 0x40000);
}
#endif

void LoadFirmwareHeaderAndSettingsOffset(void)
{
    /* The last four bytes overlap the first word of the thread context.
     * 原版读取 44 字节，末 4 字节与线程上下文的首字重叠。 */
#if FW_REGION == INTL && FW_INTL_VERSION < 4
    SubmitTransferRequest(0, &Transfer, sizeof(Transfer.header) + sizeof(u32), 0);
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 4) || FW_REGION == IQUE || FW_REGION == KOR
    SubmitTransferRequest(0, &Transfer, sizeof(Transfer.header) + sizeof(u32), sizeof(Transfer.header) + sizeof(u32), 0);
#endif
    BOOT_SHARED->settingsOffset = Transfer.header.settings << 3;
#if FW_REGION == IQUE || FW_REGION == KOR
    BOOT_SHARED->console = Transfer.header.console;
#endif
}

void LoadFirmwarePart5ToStaging(void)
{
#ifdef COMPACT_256
    BOOT_SHARED->resourceCrc = Transfer.header.resourcesCrc;
#else
    u32 offset = Transfer.header.resourcesRom << 3;

    BOOT_SHARED->resourceCrc = Transfer.header.resourcesCrc;
#if FW_REGION == INTL && FW_INTL_VERSION < 4
    SubmitTransferRequest(offset, STAGING, 0, 1);
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 4) || FW_REGION == IQUE || FW_REGION == KOR
    SubmitTransferRequest(offset, STAGING, 0, MAIN_HIGH - (u32)STAGING, 1);
#endif
#endif
    Arm7OrSharedEventFlags(BOOT_RESOURCES_STAGED);
}

void LoadSecondaryFirmwarePartsToStaging(void)
{
#ifdef COMPACT_256
    /* Preserve the normal P3/P4 staging and verification interface. */
    const u32 *src = (const u32 *)COMPACT_STREAMS;
    u32 *dst = (u32 *)STAGING;
    u32 menu = ((*src & 0xffffff) >> 2) + 7;
    u32 wireless;
    menu &= ~7u;
    if (menu < 16 || menu > COMPACT_CAPACITY - 16)
        for (;;) {}
    wireless = (((src[menu / 4] & 0xffffff) >> 2) + 7) & ~7u;
    if (wireless < 16 || menu + wireless > COMPACT_CAPACITY)
        for (;;) {}
    BOOT_SHARED->programCrc = Transfer.header.menuWirelessCrc;
    BOOT_SHARED->arm7Destination = WirelessImageStart;
    BOOT_SHARED->arm7Staging = STAGING + menu;
    BOOT_SHARED->stagedBytes = wireless;
    while (dst < (u32 *)(STAGING + menu + wireless))
        *dst++ = *src++;
#else
    u32 menu = Transfer.header.menuRom << 3;
    u32 wireless = Transfer.header.wirelessRom << 3;

    BOOT_SHARED->programCrc = Transfer.header.menuWirelessCrc;

#if FW_REGION == INTL && FW_INTL_VERSION < 4
    SubmitTransferRequest(menu, STAGING, 0, 1);
    /* The ARM7 stream follows the ARM9 stream in staging RAM.
     * 暂存时，ARM7 压缩流紧接在 ARM9 压缩流之后。 */
    BOOT_SHARED->arm7Destination = WirelessImageStart;
    BOOT_SHARED->arm7Staging = STAGING + BootRead.size;
    SubmitTransferRequest(wireless, (void *)BOOT_SHARED->arm7Staging, 0, 1);
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 4) || FW_REGION == IQUE || FW_REGION == KOR
    BOOT_SHARED->arm7Destination = WirelessImageStart;
    SubmitTransferRequest(menu, STAGING, 0, MAIN_HIGH - (u32)STAGING, 1);
    BOOT_SHARED->arm7Staging = STAGING + BootRead.size;
    #if FW_REGION == IQUE || FW_REGION == KOR
        AlignStagedStream(&BOOT_SHARED->arm7Staging);
    #endif
    {
        u8 *dst = (u8 *)BOOT_SHARED->arm7Staging;
        SubmitTransferRequest(wireless, dst, 0, MAIN_HIGH - (u32)dst, 1);
    }
    BOOT_SHARED->stagingEnd = (const u8 *)BOOT_SHARED->arm7Staging + BootRead.size;
    #if FW_REGION == IQUE || FW_REGION == KOR
        AlignStagedStream(&BOOT_SHARED->stagingEnd);
        BOOT_SHARED->stagedBytes = (const u8 *)BOOT_SHARED->stagingEnd - (const u8 *)BOOT_SHARED->arm7Staging;
    #endif
#endif
#endif
    Arm7OrSharedEventFlags(BOOT_UI_STAGED);
}
