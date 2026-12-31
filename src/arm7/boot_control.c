#include "hardware/interrupt.h"
#include "boot_launch.h"
#include "boot_channel.h"
#include "boot_transfer.h"
#include "radio_boot.h"
#ifdef COMPACT_256
    #include "compact_layout.h"
#endif
#ifdef USG
    #include "game_patch.h"
#endif

#define DISPSTAT (*(volatile u16 *)0x04000004)
#define NITRO2_REGCNT (*(volatile u16 *)0x04001080)
#ifdef EXTEND_TVOUT
#define NITRO2_DISPCNT2 (*(volatile u16 *)0x04001090)
#define NITRO2_DISPSW   (*(volatile u16 *)0x040010a0)
enum { TV_OUT = 1 << 14 };
#endif
#define SIOCNT (*(volatile u16 *)0x04000128)
#define SIOCNT32 (*(volatile u32 *)0x04000128)
#define SIODATA32 (*(volatile u32 *)0x04000120)
#define BOOT_MODE (*(volatile u16 *)0x027ff810)

#define SHARED_WRAM ((u8 *)0x037f8000)
#define STACK_SIZE 0x400

volatile u32 PendingBootState;
void (*EnterAgbMode)(void);
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    u8 EmptyAlarm[4] __attribute__((aligned(4)));
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    u32 BootSpiLockId;
    int GetArm7LockId(void);
#endif
void (*CardIrqHandler)(void);
int (*StartCard)(void);
struct FlashRequest BootRead;
struct TransferWork Transfer;
#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    u8 EmptyAlarm[4] __attribute__((aligned(4)));
#endif
static u8 TransferStack[STACK_SIZE] __attribute__((aligned(4)));

void SetPmicControlBits(u8 mask);
void SwiSoundBiasIncrease(unsigned delay);
void SwiSoundBiasDecrease(unsigned delay);
void Arm7InitServices(void);
void Arm7SetArenaLow(unsigned id, u8 *address);
void Arm7SetArenaHigh(unsigned id, u8 *address);
int StartExtendedKeys(void);
void InitSpi(u32 priority);
void InitSoundService(u32 priority);
void InitRtcService(u32 priority);
void InitializeBootProcedureCallbacks(void);
u32 EnableBootIrq(void);
void Arm7WaitForIrq(int clear, u32 bits);
int Arm7LockCard(u16 id);
int Arm7ReleaseCard(u16 id);
void StartWirelessRuntime(void);
void Arm7SwiWaitByLoop(u32 count);

#if FW_REGION == KOR || defined(EXTEND_BACKLIGHT5)
    u8 ReadPmicRegister(u16 reg);
#endif
#if FW_REGION == KOR || defined(EXTEND_HOTPLUG)
    int StartCardTransfer(void);
    void CardBlockReady(void);
#endif

#ifdef EXTEND_BACKLIGHT5
#include "backlight.h"
/* Wi-Fi identifies the board family, PMIC identifies the dimmer.
 * 无线芯片区分机型，电源芯片决定能否调光。 */
static enum BacklightMode DetectBacklight(void)
{
    u16 power, wait, chip;

    if ((ReadPmicRegister(4) & 0xf0) != 0x40)
        return LIGHT_SWITCH;

    power = POWER_CONTROL;
    wait = WIFI_WAIT;
    POWER_CONTROL = power | 2;
    WIFI_WAIT = 0x30;
    chip = *(volatile u16 *)0x04808000;
    WIFI_WAIT = wait;
    POWER_CONTROL = power;
    return chip == 0x1440 ? LIGHT_CPU20 : LIGHT_LITE;
}
#endif

#ifdef EXTEND_HOTPLUG
#include "bus_lock.h"
int Arm7TryLockBus(u16 id, struct BusLock *lock, BusCallback acquire, int maskFiq);
void Arm7AcquireCardBus(void);
int InitHotplugCard(void);
void ClearHotplugGameMemory(void);
void ResetHotplugTransferState(void);
int HotplugTransferFailed(void);
void FinishHotplugTransfer(void);
void AbortHotplugTransfer(void);
#endif
#ifdef EXTEND_PASSME
void LaunchSlot2Arm7(u32 request);
void TestSlot2Arm7(u32 request);
#endif

void RunBootTransferStateMachine(void)
{
    const volatile struct BootShared *shared = BOOT_SHARED;
    u32 zero = 0;
#ifdef EXTEND_TVOUT
    u32 tvOut = 0;
#endif
#ifdef EXTEND_HOTPLUG
    unsigned hotplugFrames = 0;
    int hotplugLoading = 0;
#endif

    Arm7SwiCpuFastSet(&zero, (void *)0x023fe800, 0x01000200);
#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    #ifdef EXTEND_TVOUT
    /* Keep only the two display controls accessible. Start with both LCDs.
     * 只开放两个显示寄存器，每次开机均使用正常双屏。 */
    NITRO2_REGCNT = 0xfcfc;
    NITRO2_DISPSW = 0;
    NITRO2_DISPCNT2 = 0;
    BOOT_SHARED->tvOutEnabled = 0;
    #else
    NITRO2_REGCNT = 0xffff;
    #endif
#endif
    SIOCNT = 0x1000;
    SIODATA32 = 0;
    SIOCNT32 = 0;

#if defined(NTR)
    SetPmicControlBits(13);
#elif defined(USG)
    SetPmicControlBits(1);
#endif
#ifdef EXTEND_BACKLIGHT5
    u32 levels = DetectBacklight();
#elif FW_REGION == KOR
    u32 levels = ReadPmicRegister(4) & 0x40;
#endif
    POWER_CONTROL = 1;
    SwiSoundBiasIncrease(16);
    ResetBootAlarms();
    Arm7InitServices();
    InitPxiChannel1Callback(PxiChannel1UserCallback);
    InitRadioPower();
#if FW_REGION == KOR || defined(EXTEND_BACKLIGHT5)
    BOOT_SHARED->backlightLevels = levels;
#endif
    Arm7SetArenaLow(8, Arm7BssEnd);
#ifdef COMPACT_256
    /* Reserve the temporary decoder until it has returned to P2.
     * 先给重建代码留出一页 WRAM，返回 P2 后恢复 Arena 上限。 */
    Arm7SetArenaHigh(8, (u8 *)COMPACT_WRAM);
#else
    Arm7SetArenaHigh(8, PxiStart);
#endif
    StartExtendedKeys();
    InitSpi(2);
    InitSoundService(3);
    InitRtcService(8);
#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    BootSpiLockId = GetArm7LockId();
#endif
    Arm7SetPxiReceiveCallback(2, ReceiveBootRequest);
    Arm7CreateThread(&Transfer.thread, RunTransferRequestServiceLoop, 0,
                     TransferStack + STACK_SIZE, STACK_SIZE, 14);

    InitializeBootProcedureCallbacks();
#if FW_REGION == KOR
    StartCard = StartCardTransfer;
    CardIrqHandler = CardBlockReady;
#endif
    Arm7SetIrqHandlers(0x80000, CardIrqHandler);
    Arm7SetIrqHandlers(1, HandleBootVBlank);
    Arm7EnableIrqMask(1);
    EnableBootIrq();
    (void)DISPSTAT;
    DISPSTAT |= 8;
    (void)REG_IME;
    REG_IME = 1;

    LoadFirmwareHeaderAndSettingsOffset();
    LoadFirmwarePart5ToStaging();
    BOOT_SHARED->arm7State = WAIT_DEVICES;

    for (;;) {
        Arm7WaitForIrq(1, 1);
#ifdef EXTEND_TVOUT
        /* Only touch the routing on a menu request, once per change.
         * 收到菜单切换请求后在垂直消隐期更新一次，平时不重写。 */
        if (shared->tvOutEnabled != tvOut) {
            tvOut = shared->tvOutEnabled;
            if (tvOut) {
                NITRO2_DISPCNT2 = 1;
                NITRO2_DISPSW = TV_OUT;
            } else {
                NITRO2_DISPSW = 0;
                NITRO2_DISPCNT2 = 0;
            }
        }
#endif

        if (shared->arm7State == WAIT_DEVICES) {
#ifdef COMPACT_256
            if (COMPACT_WORK == COMPACT_PROGRAM_READY) {
                Arm7SwiCpuFastSet(COMPACT_HELPER, (void *)COMPACT_WRAM, COMPACT_HELPER_BYTES / 4);
                ((void (*)(void))COMPACT_STREAM_ENTRY)();
                Arm7SetArenaHigh(8, PxiStart);
                COMPACT_WORK = COMPACT_STREAMS_READY;
            }
#endif
            if (BOOT_FLAGS & BOOT_DEVICES_READY) {
                if ((BOOT_FLAGS & BOOT_HAS_SLOT1) && !(BOOT_FLAGS & BOOT_LOGO_ERROR)) {
                    ClearMainRamOutsideArm9Image();
                    Arm7LockCard(0xac);
                    BOOT_SHARED->arm7State = READ_CARD;
                } else {
                    BOOT_SHARED->arm7State = WAIT_REQUEST;
                }
            }
        } else if (shared->arm7State == READ_CARD) {
#ifdef EXTEND_HOTPLUG
            if (hotplugLoading && ((BOOT_FLAGS & BOOT_CARD_CANCEL) || ++hotplugFrames > 300)) {
                AbortHotplugTransfer();
                Arm7ReleaseCard(0xac);
                BOOT_SHARED->arm7State = WAIT_REQUEST;
                Arm7OrSharedEventFlags(BOOT_SLOT1_FAILED);
                hotplugLoading = 0;
                continue;
            }
#endif
            int cardState = StartCard();
#ifdef EXTEND_HOTPLUG
            if (hotplugLoading && HotplugTransferFailed()) {
                AbortHotplugTransfer();
                Arm7ReleaseCard(0xac);
                BOOT_SHARED->arm7State = WAIT_REQUEST;
                Arm7OrSharedEventFlags(BOOT_SLOT1_FAILED);
                hotplugLoading = 0;
                continue;
            }
#endif
            if (cardState == -2) {
#ifdef EXTEND_HOTPLUG
                if (hotplugLoading)
                    FinishHotplugTransfer();
#endif
                Arm7ReleaseCard(0xac);
                Arm7OrSharedEventFlags(BOOT_SLOT1_READY);
                BOOT_SHARED->arm7State = WAIT_REQUEST;
#ifdef EXTEND_HOTPLUG
                hotplugLoading = 0;
#endif
            }
#ifdef EXTEND_HOTPLUG
        } else if (shared->arm7State == HOTPLUG_CARD || shared->arm7State == WAIT_CARD_PREVIEW) {
            /* Neither CPU holds the card lock while waiting for the other. */
            if ((BOOT_FLAGS & BOOT_CARD_CANCEL) || ++hotplugFrames > 120) {
                BOOT_SHARED->arm7State = WAIT_REQUEST;
                Arm7OrSharedEventFlags(BOOT_SLOT1_FAILED);
                continue;
            }
            if (shared->arm7State == WAIT_CARD_PREVIEW && !(BOOT_FLAGS & BOOT_CARD_RESUME))
                continue;
            if (Arm7TryLockBus(0xac, CARD_LOCK, Arm7AcquireCardBus, 0))
                continue;
            if (shared->arm7State == HOTPLUG_CARD) {
                int ok;
                ClearHotplugGameMemory();
                ok = InitHotplugCard();
                if (!ok)
                    AbortHotplugTransfer();
                Arm7ReleaseCard(0xac);
                hotplugFrames = 0;
                BOOT_SHARED->arm7State = ok ? WAIT_CARD_PREVIEW : WAIT_REQUEST;
                Arm7OrSharedEventFlags(ok ? BOOT_CARD_PREVIEW : BOOT_SLOT1_FAILED);
            } else {
                ResetHotplugTransferState();
                StartCard = StartCardTransfer;
                CardIrqHandler = CardBlockReady;
                Arm7SetIrqHandlers(0x80000, CardBlockReady);
                hotplugFrames = 0;
                hotplugLoading = 1;
                BOOT_SHARED->arm7State = READ_CARD;
            }
#endif
        } else if (shared->arm7State == WAIT_REQUEST || shared->arm7State == UI_STAGED) {
            /* Consume the pending PXI request only while idle or after staging.
             * 仅在空闲或完成暂存后接收待处理的 PXI 请求。 */
            u32 next = PendingBootState;

#ifdef EXTEND_PASSME
            /* Slot-2 launch has its own mailbox. UI requests retain their PXI slot. */
            u32 request = shared->arm9State;
            if (request == SLOT2_TEST_CARD || request == SLOT2_TEST_IMAGE) {
                TestSlot2Arm7(request);
                continue;
            }
            if ((BOOT_FLAGS & BOOT_SLOT2_NDS) &&
                (request == SLOT2_CARD_BOOT || request == SLOT2_IMAGE_BOOT)) {
                LaunchSlot2Arm7(request);
                for (;;) {}
            }
#endif
#ifdef EXTEND_HOTPLUG
            if ((BOOT_FLAGS & BOOT_CARD_INSERTED) &&
                !(BOOT_FLAGS & (BOOT_SLOT1_READY | BOOT_SLOT1_FAILED))) {
                hotplugFrames = 0;
                BOOT_SHARED->arm7State = HOTPLUG_CARD;
                continue;
            }
#endif
            if (next) {
                BOOT_SHARED->arm7State = next;
                PendingBootState = 0;
            }
        } else if (shared->arm7State == START_PROGRAM) {
            if (BOOT_SHARED->arm9State == 7) {
            #if FW_REGION == INTL && FW_INTL_VERSION == 6
                ApplyGamePatch();
                ApplyKeyedPatch();
            #elif defined(USG)
                (void)REG_IME;
                REG_IME = 0;
                Arm7SetIrqMask(0);
                ApplyPatternPatch();
            #endif

                ResetArm7Peripherals();
                REG_IPCSYNC = 0x2100;
                break;
            }
        } else if (shared->arm7State == STAGE_UI) {
            LoadSecondaryFirmwarePartsToStaging();
            BOOT_SHARED->arm7State = UI_STAGED;
        } else if (shared->arm7State == START_WIRELESS) {
        #if FW_REGION == KOR || defined(EXTEND_HOTPLUG)
            InitializeBootProcedureCallbacks();
        #endif
            BOOT_MODE = 6;
            StartCard();
            StartWirelessRuntime();
            BOOT_SHARED->arm7State = WAIT_REQUEST;
        } else if (shared->arm7State == ENTER_AGB) {
            if (BOOT_SHARED->arm9State == 9) {
                (void)REG_IME;
                REG_IME = 0;
                /* Run the scanline wait and mode switch from shared WRAM.
                 * 在共享 WRAM 中等待扫描线并切换到 GBA 模式。 */
                Arm7SwiCpuFastSet(WaitVCount200ThenEnterAgbMode, SHARED_WRAM, 0x100);
                SwiSoundBiasDecrease(16);
                Arm7SwiWaitByLoop(0x1000);
                ((void (*)(void))SHARED_WRAM)();
            }
        }
    }
}
