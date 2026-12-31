#include "nitro/mi.h"
#include "hardware/interrupt.h"
#include "timer.h"
#include "backlight.h"
#include "boot_launch.h"
#ifdef EXTEND_HOTPLUG
    #include "menu_cards.h"
#endif
#include "lid.h"
#include "boot_menu.h"
#include "dtcm.h"
#include "messages.h"
#include "settings_pages.h"
#include "system_frame.h"

#if defined(USG) || defined(EXTEND_BACKLIGHT5)
    #include "user_settings.h"
    #include "boot_info.h"
#endif

#define POWER_CONTROL (*(volatile u16 *)0x04000304)
#define SUB_DISPLAY (*(volatile u32 *)0x04001000)
#define VRAM_A ((void *)0x06800000)
#define OAM ((void *)0x07000000)
#define BG_PALETTE ((void *)0x05000000)

void RunPictoChat(void);
void RunDownloadScreen(void);
void InitArm9System(void);
void InitDisplay(void);
void InitTouch(void);
void AddLcdcBanks(unsigned mask);
unsigned DisableLcdcBanks(void);
void Arm9SetIrqHandlers(u32 bits, void (*handler)(void));
u32 Arm9EnableIrqs(u32 bits);
u32 Arm9EnableIrqReturnPriorMask(void);
unsigned SetVBlankIrq(int enabled);
void InitVibration(void);
void InitSystemFonts(void);
#ifdef COMPACT_256
void FinishBootFonts(void (*draw)(unsigned));
#endif
void InitFrameState(void);
void ReadBootOptions(void);
void CheckSlot2Boot(void);
void UpdateSystemFrame(void);
void DisableMainDisplay(void);

static const struct UiEntrypoints UiEntrypoints = {
    RunPictoChat, RunDownloadScreen, FirmwareUiEntry
};

void SignalVBlank(void)
{
    SetIrqFlags(1);
}

void FirmwareMainLoop(void)
{
    int menuActive = 0;
    int target = STAY_IN_MENU;
    volatile u32 hideSprites, clearVram, clearPalette;

    InitBootSharedState(&UiEntrypoints);
    InitArm9System();
    InitTick();
    InitDisplay();
    InitTouch();
#if FW_REGION == IQUE || FW_REGION == KOR || defined(NTR)
    POWER_CONTROL = (POWER_CONTROL & ~0x20e) | 0x20e;
#endif
    AddLcdcBanks(0x1ff);
    clearVram = 0;
    MIi_CpuClearFast(clearVram, VRAM_A, 0xa4000);
    DisableLcdcBanks();
    hideSprites = 192;
    MIi_CpuClearFast(hideSprites, OAM, 0x400);
    clearPalette = 0;
    MIi_CpuClearFast(clearPalette, BG_PALETTE, 0x400);

    Arm9SetIrqHandlers(1, SignalVBlank);
    Arm9EnableIrqs(1);
    (void)REG_IME;
    REG_IME = 1;
    Arm9EnableIrqReturnPriorMask();
    SetVBlankIrq(1);
    InitRtc();
    if (WaitForBootResources())
        return;
    UpdateBootState();
    InitLidAndSleepState();
    InitVibration();
#if FW_REGION == INTL || defined(NTR)
    InitSystemFonts();
    InitMessageBanks();
    InitUiSound();
#endif
    InitFrameState();
    ReadBootOptions();
    CheckSlot2Boot();

#if defined(EXTEND_BACKLIGHT5) && defined(NTR)
    if (BOOT_SHARED->backlightLevels != LIGHT_SWITCH)
        WritePowerRegister(4, (u16)(u32)USER_SETTINGS->brightness);
#elif defined(USG)
    {
        int screen = 2;
        if (GetFrameState()->bootSlot2)
            screen = USER_SETTINGS->gbaOnTouchScreen;
    #if defined(EXTEND_BACKLIGHT5)
        if (BOOT_SHARED->backlightLevels != LIGHT_SWITCH)
            WritePowerRegister(4, (u16)(u32)USER_SETTINGS->brightness);
    #elif FW_REGION == INTL || FW_REGION == IQUE
        WritePowerRegister(4, (u16)(u32)USER_SETTINGS->brightness);
    #elif FW_REGION == KOR
        if (HAS_LIGHT_LEVELS)
            WritePowerRegister(4, (u16)(u32)USER_SETTINGS->brightness);
        else
            USER_SETTINGS->brightness = 1;
    #endif
        SetBacklight(screen, 1);
    }
#endif

#if (FW_REGION == IQUE || FW_REGION == KOR) && defined(USG)
#ifdef COMPACT_256
    if (GetFrameState()->bootSlot2)
        FinishBootFonts(0);
#else
    if (BOOT_FLAGS & BOOT_RESOURCES_STAGED)
        DecompressAndCheckP5();
    Arm9OrSharedEventFlags(BOOT_DEVICES_READY);
    InitSystemFonts();
    InitMessageBanks();
#endif
    InitUiSound();
#endif

    /* A direct Slot-2 boot skips menu setup but still polls both CPUs' shared state.
     * 直接启动 Slot-2 时跳过菜单初始化，仍逐帧检查双 CPU 的共享状态。 */
    if (GetFrameState()->bootSlot2) {
        target = START_SLOT2;
    } else {
        InitBootMenu();
        menuActive = 1;
    }

    for (;;) {
        RefreshFirmwareUiRenderBuffers();
#ifdef EXTEND_HOTPLUG
        /* Commit the icon alongside the title for the OAM list just presented. */
        if (menuActive && MenuCardsActive)
            UploadPendingMenuIcon();
#endif
        UploadTextTiles(ResetMainTextContext());
        UploadTextTiles(ResetSubTextContext());
        UpdateSystemFrame();
        if (UpdateBootState())
            return;

        /* Send the UI request once. Keep polling until the boot state changes.
         * 菜单只发一次界面请求，后续帧继续等待启动状态切换。 */
        if (menuActive) {
            target = UpdateBootMenu();
            if (target != STAY_IN_MENU) {
#ifdef EXTEND_HOTPLUG
                if (target == OPEN_SETTINGS || target == OPEN_PICTOCHAT || target == OPEN_DOWNLOAD_PLAY)
                    BeginBackgroundCards();
#endif
                switch (target) {
                case OPEN_SETTINGS: RequestSettings(); break;
                case OPEN_PICTOCHAT: RequestPictoChat(); break;
                case OPEN_DOWNLOAD_PLAY: RequestDownloadPlay(); break;
                }
                menuActive = 0;
            }
        }
        switch (target) {
        case STAY_IN_MENU:
            break;
        case OPEN_SETTINGS:
        case OPEN_PICTOCHAT:
        case OPEN_DOWNLOAD_PLAY:
            PollUiLaunch();
            break;
        case START_SLOT1:
            DisableMainDisplay();
            SUB_DISPLAY &= ~0x10000;
            RequestSlot1();
            break;
        case START_SLOT2:
            DisableMainDisplay();
            SUB_DISPLAY &= ~0x10000;
#ifdef EXTEND_PASSME
            if (!GetFrameState()->bootSlot2 && MenuSlot2NdsMode()) {
                LaunchSlot2Nds();
                for (;;) {}
            }
#endif
            RequestSlot2();
            break;
        }
        UpdateUiSound();
    }
}
