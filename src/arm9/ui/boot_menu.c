#include "backlight.h"
#include "boot_menu.h"
#include "ui_sound.h"
#include "dialog.h"
#include "system_frame.h"
#include "text_layouts.h"
#include "ui_flags.h"

#ifdef USG
    #include "user_settings.h"
    void SaveUserSettings(struct UserSettings *settings);
#endif
#define SUB_DISPLAY (*(volatile u32 *)0x04001000)
#define SUB_BLEND ((volatile u32 *)0x04001050)
#define SUB_ALPHA (*(volatile u16 *)0x04001052)
#define MAIN_BRIGHT ((volatile u16 *)0x0400006c)
#define SUB_BRIGHT ((volatile u16 *)0x0400106c)

enum { KEY_A = 1 };

struct BootMenu BootMenu;

void ReadCurrentTime(struct Time *time);
void UpdateMenuPanels(void);
void SetupMenuPanels(void);
void UpdatePanelFade(void);
void StartPanelFade(void);
void SetAlphaBlend(volatile u32 *control, unsigned first, unsigned second, unsigned eva, unsigned evb);
void SetMasterBrightness(volatile u16 *reg, int brightness);
#ifdef EXTEND_HOTPLUG
#include "menu_cards.h"
#include "legacy_slot1.h"
#else
    int WasSlot2Removed(void);
#endif

static void SlideBackToMenu(void);
static void UpdateAlarmTransition(void);
static void SlideToAlarm(void);
static int FadeToGame(void);
static int SlideSelection(void);
static void HandleMenuInput(struct CardButtons *buttons);
static void BeginSelection(void);
static void FadeInButtons(void);
static void FadeInBackground(void);
static int FadeOutIntro(void);
static void WaitForIntroInput(void);
static void FadeInWarning(void);

static void FadeInWarning(void)
{
    BootMenu.fade++;
    UpdateBootAnimation(&BootMenu.animation);
    if (BootMenu.fade <= 15) {
        int alpha = BootMenu.fade * 16 / 15;
        SUB_ALPHA = alpha | ((16 - alpha) << 8);
    } else {
        BootMenu.fade = 0;
        BootMenu.state = WAIT_FOR_INPUT;
    }
}

static void WaitForIntroInput(void)
{
    BootMenu.fade++;
    UpdateBootAnimation(&BootMenu.animation);
    if (BootMenu.blink) {
        int frame = BootMenu.fade - 90;
        int t = frame % 30;
        if ((frame / 30) & 1) {
            BootMenu.shade1 = 31 * t / 30;
            BootMenu.shade2 = (31 * t + 20 * (30 - t)) / 30;
        } else {
            BootMenu.shade1 = (30 - t) * 31 / 30;
            BootMenu.shade2 = (t * 20 + (30 - t) * 31) / 30;
        }
    }
    /* Start blinking at frame 90. All exit paths wait until the next frame.
     * 第 90 帧开始闪烁，从下一帧起才处理输入、超时和快捷启动。 */
    if (BootMenu.fade == 90)
        BootMenu.blink = 1;
    if (BootMenu.fade > 90 && (KeysHeld(0xfff) || TouchPressed() || BootMenu.fade > 3600
        || GetFrameState()->allowShortcut || GetFrameState()->forceSlot1)) {
        if (BootMenu.fade <= 3600 && !GetFrameState()->allowShortcut && !GetFrameState()->forceSlot1)
            PlayUiSound(SFX_BOOT_FADE);
        FadeBootAnimation(&BootMenu.animation);
        BootMenu.fade = 0;
        BootMenu.state = FADE_OUT_INTRO;
    }
}

static int FadeOutIntro(void)
{
    int result = STAY_IN_MENU;
    struct FrameState *state = GetFrameState();
    UpdateBootAnimation(&BootMenu.animation);
    if (++BootMenu.fade <= 15) {
        int alpha = BootMenu.fade * 16 / 15;
        SUB_ALPHA = (16 - alpha) | (alpha << 8);
        if (BootMenu.fade == 15) {
            BootMenu.updateShades = 0;
            BootMenu.showLogo = 0;
        }
    } else if (state->autoSlot1 || state->forceSlot1) {
#if FW_REGION == INTL && FW_INTL_VERSION < 3
        result = START_SLOT1;
    } else if (state->allowShortcut) {
        result = OPEN_SETTINGS;
    } else {
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
        StartChatBufferProcessor();
        result = START_SLOT1;
    } else if (state->allowShortcut) {
        StartChatBufferProcessor();
        result = OPEN_SETTINGS;
    } else {
        StartChatBufferProcessor();
#endif
        SUB_DISPLAY = (SUB_DISPLAY & ~0x1f00) | 0x1200;
        SetAlphaBlend(SUB_BLEND, 2, 32, 0, 16);
#ifdef EXTEND_HOTPLUG
        BeginMenuCards();
        if (BootMenu.slot1 && !BootMenu.banner.version)
            ShowMenuCardBanner();
#endif
        SetupMenuPanels();
        BootMenu.reloadPalette = 1;
        BootMenu.showPanels = 1;
        BootMenu.fade = 0;
        BootMenu.state = FADE_IN_BACKGROUND;
    }
    return result;
}

static void FadeInBackground(void)
{
    if (++BootMenu.fade <= 15) {
        int alpha = BootMenu.fade * 16 / 15;
        SUB_ALPHA = alpha | ((16 - alpha) << 8);
    } else {
        SetAlphaBlend(SUB_BLEND, 0, 2, 0, 16);
        BootMenu.fade = 0;
        BootMenu.showMenu = 1;
        BootMenu.state = FADE_IN_BUTTONS;
    }
}

static void FadeInButtons(void)
{
    if (++BootMenu.fade <= 15) {
        int alpha = BootMenu.fade * 16 / 15;
        SUB_ALPHA = alpha | ((16 - alpha) << 8);
    } else {
        *(volatile u16 *)SUB_BLEND = 0;
        BootMenu.fade = 0;
        BootMenu.state = BROWSE_MENU;
    }
}

static void BeginSelection(void)
{
    PlayUiSound(SFX_SELECT);
    BootMenu.state = SLIDE_SELECTION;
}


static void HandleMenuInput(struct CardButtons *buttons)
{
    int selected;
    MoveMenuFocus(&BootMenu);
    selected = BootMenu.focus.selected;
#ifdef EXTEND_HOTPLUG
    if ((selected == SLOT1 && !BootMenu.slot1) ||
        (selected == SLOT2 && !BootMenu.slot2)) {
        InitMenuFocus(&BootMenu);
        return;
    }
#endif
    if (CardButtonReleased(buttons, 5) || (KeysPressed(KEY_A) && selected == SETTINGS)) {
        BeginSelection();
        BootMenu.action = SETTINGS;
    } else if (CardButtonReleased(buttons, 0) || (KeysPressed(KEY_A) && selected == PICTOCHAT)) {
        BeginSelection();
        BootMenu.action = PICTOCHAT;
        StartPanelFade();
        BootMenu.hidePanels = 1;
    } else if (CardButtonReleased(buttons, 2) || (KeysPressed(KEY_A) && selected == DOWNLOAD_PLAY)) {
        BeginSelection();
        BootMenu.action = DOWNLOAD_PLAY;
    } else if ((BootMenu.slot1 && CardButtonReleased(buttons, 1)) || (KeysPressed(KEY_A) && selected == SLOT1)) {
#ifdef EXTEND_HOTPLUG
        if (BootMenu.legacy) {
            if (BootLegacySlot1())
                LaunchLegacyImage();
            else
                PlayUiSound(SFX_INVALID);
            return;
        }
#endif
#ifdef EXTEND_HOTPLUG
        if (!SelectSlot1Game())
            return;
#endif
        BeginSelection();
        BootMenu.action = SLOT1;
    } else if ((BootMenu.slot2 && CardButtonReleased(buttons, 3)) || (KeysPressed(KEY_A) && selected == SLOT2)) {
#ifdef EXTEND_HOTPLUG
        if (!SelectSlot2Game())
            return;
#endif
        BeginSelection();
        BootMenu.action = SLOT2;
    } else if (CardButtonPressed(buttons, 4) || (KeysPressed(KEY_A) && selected == ALARM_CLOCK)) {
        PlayUiSound(SFX_ALARM_SETUP);
        SetUiFlag0();
        BootMenu.openingAlarm = 1;
        BootMenu.state = SLIDE_TO_ALARM;
    } else if (CardButtonPressed(buttons, 6) || (KeysPressed(KEY_A) && selected == BACKLIGHT)) {
    #if defined(NTR)
        GetFrameState()->backlightEnabled = !GetFrameState()->backlightEnabled;
        if (GetFrameState()->backlightEnabled) {
            PlayUiSound(SFX_LIGHT_ON);
            SetBacklight(2, 1);
        } else {
            PlayUiSound(SFX_LIGHT_OFF);
            SetBacklight(2, 0);
        }
    #elif defined(USG)
        #if FW_REGION == INTL || FW_REGION == IQUE
            unsigned char level = (USER_SETTINGS->brightness + 1) & 3;
        #elif FW_REGION == KOR
            unsigned level = (USER_SETTINGS->brightness + 1) & 3;
        #endif
        USER_SETTINGS->brightness = (u16)(u32)level;
        RestoreBacklight();
        PlayUiSound(SFX_LIGHT_ON);
        SaveUserSettings(USER_SETTINGS);
    #endif
    }
}

static int SlideSelection(void)
{
    int result = STAY_IN_MENU;
    struct MenuTile *tile = &BootMenu.tiles[BootMenu.action];
    if (tile->config.y > -120)
        tile->config.y -= 6;

    if (++BootMenu.fade <= 30) {
        int alpha = BootMenu.fade * 16 / 30;
        SetAlphaBlend(SUB_BLEND, 0, 2, 16 - alpha, alpha);
    } else {
        switch (BootMenu.action) {
        case SETTINGS: result = OPEN_SETTINGS; break;
        case PICTOCHAT: result = OPEN_PICTOCHAT; break;
        case DOWNLOAD_PLAY: result = OPEN_DOWNLOAD_PLAY; break;
        case SLOT1:
        case SLOT2:
            BootMenu.fade = 0;
            BootMenu.state = FADE_TO_GAME;
            break;
        }
    }
    UpdatePanelFade();
    return result;
}

static int FadeToGame(void)
{
    int result = STAY_IN_MENU;
#ifdef EXTEND_HOTPLUG
    if (BootMenu.fade >= 30 && ((BootMenu.action == SLOT1 && !ConfirmSlot1Launch()) ||
                                (BootMenu.action == SLOT2 && !ConfirmSlot2Launch()))) {
        if (BootMenu.state == FADE_TO_GAME && ++BootMenu.fade >= 30 + 120)
            CancelMenuCardSelection(BootMenu.action);
        return STAY_IN_MENU;
    }
#endif
    if (++BootMenu.fade <= 30) {
        int brightness = BootMenu.fade * 16 / 30;
        SetMasterBrightness(MAIN_BRIGHT, brightness);
        SetMasterBrightness(SUB_BRIGHT, brightness);
    } else {
        switch (BootMenu.action) {
        case SLOT1: result = START_SLOT1; break;
        case SLOT2:
            result = START_SLOT2;
            break;
        }
    }
    return result;
}

static void SlideToAlarm(void)
{
    if (BootMenu.offset != 176)
        BootMenu.offset += 8;
    else {
        ShowAlarmTime(&BootMenu.alarm);
        BootMenu.state = ALARM_ACTIVE;
        BootMenu.alarm.dismissed = 0;
        BootMenu.alarm.state = ALARM_CONFIRM;
    }
}

static void UpdateAlarmTransition(void)
{
    if (BootMenu.nextState == RETURN_TO_MENU) {
        ClearUiFlag0();
        BootMenu.state = RETURN_TO_MENU;
        BootMenu.nextState = BROWSE_MENU;
    } else if (BootMenu.alarm.nextState == ALARM_VIBRATION) {
        BootMenu.alarm.nextState = ALARM_IDLE;
        BootMenu.alarm.state = ALARM_VIBRATION;
        ShowDialog(58, 1);
    } else if (BootMenu.alarm.nextState == ALARM_ENTER) {
        ClearUiFlag0();
        SetAlarmDisplay(1);
        BootMenu.alarm.nextState = ALARM_IDLE;
        BootMenu.alarm.state = ALARM_ENTER;
    } else if (BootMenu.alarm.nextState == ALARM_FADE_IN) {
        ClearUiFlag0();
        BootMenu.alarm.nextState = ALARM_IDLE;
        BootMenu.alarm.state = ALARM_FADE_IN;
    } else if (BootMenu.alarm.nextState == ALARM_LEAVE) {
        BootMenu.alarm.nextState = ALARM_IDLE;
        BootMenu.alarm.state = ALARM_LEAVE;
    } else if (BootMenu.alarm.nextState == ALARM_RUNNING) {
        ClearUiFlag0();
        BootMenu.alarm.nextState = ALARM_IDLE;
        BootMenu.alarm.state = ALARM_RUNNING;
    } else if (BootMenu.alarm.nextState == ALARM_IDLE) {
        ClearUiFlag0();
        BootMenu.state = RETURN_TO_MENU;
    }
}

static void SlideBackToMenu(void)
{
    if (BootMenu.offset != 0)
        BootMenu.offset -= 8;
    else {
        BootMenu.openingAlarm = 0;
        BootMenu.state = BROWSE_MENU;
    }
}


int UpdateBootMenu(void)
{
    int result = STAY_IN_MENU;
    struct CardButtons *buttons = &BootMenu.buttons;
    struct AlarmUi *alarm = &BootMenu.alarm;

    UpdateInputState();
#ifdef EXTEND_HOTPLUG
    if (BootMenu.showPanels) {
        UpdateMenuCards();
        DrainLegacyRequest();
    }
#endif
    ResetSpriteLists();
    if (BootMenu.showPanels && !BootMenu.hidePanels)
        UpdateMenuPanels();
    UpdateDialogChoices();
    UpdateDialogPanel();
    UpdateCardButtons(buttons);
    ReadCurrentTime(&BootMenu.alarm.now);

    switch (BootMenu.alarm.state) {
    case ALARM_IDLE:
        switch (BootMenu.state) {
        case FADE_IN_WARNING: FadeInWarning(); break;
        case WAIT_FOR_INPUT: WaitForIntroInput(); break;
        case FADE_OUT_INTRO: result = FadeOutIntro(); break;
        case FADE_IN_BACKGROUND: FadeInBackground(); break;
        case FADE_IN_BUTTONS: FadeInButtons(); break;
        case BROWSE_MENU: HandleMenuInput(buttons); break;
        case SLIDE_SELECTION: result = SlideSelection(); break;
        case FADE_TO_GAME: result = FadeToGame(); break;
        case SLIDE_TO_ALARM: SlideToAlarm(); break;
        case ALARM_ACTIVE: UpdateAlarmTransition(); break;
        case RETURN_TO_MENU: SlideBackToMenu(); break;
        }
        break;
    case ALARM_CONFIRM: ConfirmAlarm(buttons, alarm); break;
    case ALARM_VIBRATION: ChooseAlarmVibration(buttons, alarm); break;
    case ALARM_ENTER: EnterAlarmUi(alarm); break;
    case ALARM_FADE_IN: FadeInAlarm(alarm); break;
    case ALARM_WAITING: WaitForAlarm(alarm); break;
    case ALARM_RUNNING: UpdateRingingAlarm(alarm); break;
    case ALARM_FADE_OUT: FadeOutAlarm(alarm); break;
    case ALARM_LEAVE: LeaveAlarmUi(alarm); break;
    case ALARM_PROMPT: ConfirmStopAlarm(buttons, alarm); break;
    }
#ifndef EXTEND_HOTPLUG
    if (WasSlot2Removed()) {
        DrawMessage(&BootMenu.tiles[SLOT2].label, &TextLayouts.boot, 48);
        BootMenu.tiles[SLOT2].label.palette = 4;
        BootMenu.slot2 = 0;
        BootMenu.slot2Present = 0;
    }
#endif
    UpdateElapsedTime(&BootMenu.alarm);
    if (result)
        BootMenu.showMenu = 0;
    DrawBootMenu();
    return result;
}
