#include "types.h"
#include "color.h"
#include "graphics_resources.h"
#include "dialog.h"
#include "dtcm.h"
#include "graphics_load.h"
#include "input.h"
#include "messages.h"
#include "settings_pages.h"
#include "setup_steps.h"
#include "system_frame.h"
#include "ui_controls.h"
#include "ui_flags.h"
#include "ui_sound.h"
#include "user_settings.h"

#define SUB_BG0 (*(volatile u16 *)0x04001008)
#define SUB_SCROLL(n) (*(volatile u32 *)(0x04001010 + (n) * 4))

static const u16 SettingsBackdrop = RGB(31, 31, 31);

typedef void (*UiCallback)(void);
static struct {
    UiCallback entries[8];
    int count;
} Callbacks;

enum PagePhase { IDLE, ENTER, ACTIVE, LEAVE };

struct PageState {
    int current, pending, phase;
};

void Arm9SetIrqHandlers(u32 bits, UiCallback handler);
void ApplyMenuPanels(void);
void ResetUserProfile(void);
void ResetUiStateResources(void);
void ResetPanelMessages(void);
void BeginIdleScreen(void);
void UpdateIdleScreen(void);
void EndIdleScreen(void);
void UpdateSystemFrame(void);
void UpdateMenuPanels(void);
void UpdateSetupDialogs(void);

void ClearRegisteredCallbacks(void)
{
    int i;

    for (i = 0; i < 8; i++)
        Callbacks.entries[i] = 0;
    Callbacks.count = 0;
}

void RegisterCallback(UiCallback callback)
{
    Callbacks.entries[Callbacks.count++] = callback;
}

static void RunRegisteredCallbacks(void)
{
    int i;

    /* Mark VBlank before uploading sprites and running the current page callbacks.
     * 先记录 VBlank，再提交精灵并执行当前页面的回调。 */
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    GetDtcm()->irqFlags |= 1;
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    struct Dtcm *dtcm = GetDtcm();
    dtcm->irqFlags = dtcm->irqFlags | 1;
#endif
    UploadSpriteLists();
    ApplyMenuPanels();
    for (i = 0; i < Callbacks.count; i++)
        Callbacks.entries[i]();
}

static void InitializeUiRuntime(void)
{
    int theme = USER_SETTINGS->profile.theme;
    struct FrameState *frame = GetFrameState();
    const u8 *palette;

    Arm9SetIrqHandlers(1, RunRegisteredCallbacks);
    SUB_BG0 = (SUB_BG0 & 0x43) | 0x10;
    SUB_SCROLL(0) = 0;
    SUB_BG0 = (SUB_BG0 & ~3) | 3;
    SUB_SCROLL(1) = (25 << 16) | 17;

    InitSpriteList(GetSubSpriteList());
    LoadSpriteResource(GetSubSpriteList(), &MenuCells);
    LoadSubObjPalette(Palette4, 0, Palette5 - Palette4);
    LoadSubBgPalette(Palette0, 0, Palette1 - Palette0);
    LoadSubBgPalette(&SettingsBackdrop, 0, sizeof(SettingsBackdrop));
    palette = Palette6 + theme * 32;
    LoadSubObjPalette(palette, 0x1e0, 32);
    LoadSubBgPalette(palette, 0x1e0, 32);

    ClearRegisteredCallbacks();
    if (frame->allowShortcut) {
        InitDialogChoices(37, 41, 2);
        ResetUserProfile();
    } else {
        InitDialogChoices(37, 41, 6);
        SetUiFlag0();
    }
}

static void ProcessPendingUiState(struct PageState *page)
{
    int done;

    /* The pending page starts on the frame after the previous page closes.
     * 当前页面退出后，下一帧才初始化待进入的页面。 */
    if (page->pending && page->phase == IDLE) {
        page->current = page->pending;
        RefreshFirmwareUiRenderBuffers();
        ResetUiStateResources();
        switch (page->current) {
        case PAGE_SETTINGS:     InitSettingsMenu(); break;
        case PAGE_GBA_SCREEN:   InitGbaScreen(); break;
        case PAGE_LANGUAGE:     InitLanguageMenu(); break;
        case PAGE_THEME:        InitThemeMenu(); break;
        case PAGE_CALIBRATION:  InitCalibration(); break;
        case PAGE_NAME:         InitNameEditor(); break;
        case PAGE_MESSAGE:      InitMessageEditor(); break;
        case PAGE_ALARM:        InitAlarmMenu(); break;
        case PAGE_TIME:         InitTimeMenu(); break;
        case PAGE_DATE:         InitDateMenu(); break;
        case PAGE_BIRTHDAY:     InitBirthdayMenu(); break;
        case PAGE_BOOT_MODE:    InitBootModeMenu(); break;
        case PAGE_SETUP:        InitSetupScreen(); break;
        case PAGE_NOTICE:       InitSetupNotice(); break;
        }
        page->pending = PAGE_NONE;
        page->phase = ENTER;
    }

    switch (page->phase) {
    case ENTER:
        done = 0;
        BeginIdleScreen();
        switch (page->current) {
        case PAGE_SETTINGS:     done = ShowSettingsMenu(); break;
        case PAGE_GBA_SCREEN:   done = ShowGbaScreen(); break;
        case PAGE_LANGUAGE:     done = FadeInLanguageMenu(); break;
        case PAGE_THEME:        done = FadeInThemeMenu(); break;
        case PAGE_CALIBRATION:  done = FadeInCalibration(); break;
        case PAGE_NAME:         done = ShowNameEditor(); break;
        case PAGE_MESSAGE:      done = ShowMessageEditor(); break;
        case PAGE_ALARM:        done = ShowAlarmMenu(); break;
        case PAGE_TIME:         done = ShowTimeMenu(); break;
        case PAGE_DATE:         done = ShowDateMenu(); break;
        case PAGE_BIRTHDAY:     done = ShowBirthdayMenu(); break;
        case PAGE_BOOT_MODE:    done = ShowBootModeMenu(); break;
        case PAGE_SETUP:        done = ShowSetupScreen(); break;
        case PAGE_NOTICE:       done = ShowSetupNotice(); break;
        }
        if (done)
            page->phase = ACTIVE;
        break;
    case ACTIVE:
        UpdateIdleScreen();
        switch (page->current) {
        case PAGE_SETTINGS:     page->pending = UpdateSettingsMenu(); break;
        case PAGE_GBA_SCREEN:   page->pending = UpdateGbaScreen(); break;
        case PAGE_LANGUAGE:     page->pending = UpdateLanguageMenu(); break;
        case PAGE_THEME:        page->pending = UpdateThemeMenu(); break;
        case PAGE_CALIBRATION:  page->pending = UpdateCalibration(); break;
        case PAGE_NAME:         page->pending = UpdateNameEditor(); break;
        case PAGE_MESSAGE:      page->pending = UpdateMessageEditor(); break;
        case PAGE_ALARM:        page->pending = UpdateAlarmMenu(); break;
        case PAGE_TIME:         page->pending = UpdateTimeMenu(); break;
        case PAGE_DATE:         page->pending = UpdateDateMenu(); break;
        case PAGE_BIRTHDAY:     page->pending = UpdateBirthdayMenu(); break;
        case PAGE_BOOT_MODE:    page->pending = UpdateBootModeMenu(); break;
        case PAGE_SETUP:        page->pending = UpdateSetupScreen(); break;
        case PAGE_NOTICE:       page->pending = UpdateSetupNotice(); break;
        }
        if (page->pending)
            page->phase = LEAVE;
        break;
    case LEAVE:
        done = 0;
        EndIdleScreen();
        switch (page->current) {
        case PAGE_SETTINGS:     done = HideSettingsMenu(); break;
        case PAGE_GBA_SCREEN:   done = HideGbaScreen(); break;
        case PAGE_LANGUAGE:     done = FadeOutLanguageMenu(); break;
        case PAGE_THEME:        done = FadeOutThemeMenu(); break;
        case PAGE_CALIBRATION:  done = FadeOutCalibration(); break;
        case PAGE_NAME:         done = HideNameEditor(); break;
        case PAGE_MESSAGE:      done = HideMessageEditor(); break;
        case PAGE_ALARM:        done = HideAlarmMenu(); break;
        case PAGE_TIME:         done = HideTimeMenu(); break;
        case PAGE_DATE:         done = HideDateMenu(); break;
        case PAGE_BIRTHDAY:     done = HideBirthdayMenu(); break;
        case PAGE_BOOT_MODE:    done = HideBootModeMenu(); break;
        case PAGE_SETUP:        done = FinishUiState(); break;
        case PAGE_NOTICE:       done = HideSetupNotice(); break;
        }
        if (done)
            page->phase = IDLE;
        break;
    }
}

void FirmwareUiEntry(void)
{
    struct FrameState *frame = GetFrameState();
    struct PageState page;

    RefreshFirmwareUiRenderBuffers();
    page.current = PAGE_NONE;
    page.phase = IDLE;
    InitializeUiRuntime();
    if (frame->allowShortcut) {
        page.pending = PAGE_SETUP;
    } else {
        page.pending = PAGE_SETTINGS;
        ResetPanelMessages();
    }
    InitSettingsIcons();
    InitInputState();

    for (;;) {
        RefreshFirmwareUiRenderBuffers();
        UploadTextTiles(ResetMainTextContext());
        UploadTextTiles(ResetSubTextContext());
        UpdateSystemFrame();
        UpdateInputState();
        ResetSpriteLists();
        if (frame->allowShortcut)
            UpdateSetupSteps();
        else
            UpdateMenuPanels();
        UpdateSetupDialogs();
        ProcessPendingUiState(&page);
        UpdateUiSound();
    }
}
