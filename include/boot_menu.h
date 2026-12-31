#ifndef BOOT_MENU_H
#define BOOT_MENU_H

#include "alarm_ui.h"
#include "boot_animation.h"
#include "card_banner.h"
#include "input.h"

enum MenuState {
    FADE_IN_WARNING, WAIT_FOR_INPUT, FADE_OUT_INTRO, FADE_IN_BACKGROUND, FADE_IN_BUTTONS,
    BROWSE_MENU, SLIDE_SELECTION, FADE_TO_GAME, SLIDE_TO_ALARM, ALARM_ACTIVE, RETURN_TO_MENU
};

enum LaunchTarget {
    STAY_IN_MENU, OPEN_SETTINGS, OPEN_PICTOCHAT, OPEN_DOWNLOAD_PLAY, START_SLOT1, START_SLOT2
};

enum MenuItem {
    SETTINGS, SLOT2, DOWNLOAD_PLAY, PICTOCHAT, SLOT1, ALARM_CLOCK, BACKLIGHT
};

struct MenuButton {
    short x, y;
    int cell, message, button;
};

struct MenuTile {
    struct MenuButton config;
    struct MessageBox label;
};

struct CardButtons {
    struct TouchButtons touch;
    int choice;
};

struct FocusPoint {
    fx32 x, y;
};

struct FocusCorner {
    fx32 x, y;
    int cell;
};

struct MenuFocus {
    struct FocusCorner corners[4];
    int selected, column;
};

struct BootMenu {
    struct MenuTile tiles[5];
    int state, nextState;
    struct CardButtons buttons;
    struct MenuFocus focus;
#ifdef COMPACT_256
    volatile int introDue;
#else
    int unknown17c;
#endif
    struct BootAnimation animation;
    struct AlarmUi alarm;
    int action, fade, unknownB0C, offset;
    const void *layout;
    struct CardBanner banner;
    int language;
    int shade1, shade2;
    u32 shades;
    u32 updateShades : 1;
    u32 showMenu : 1;
    u32 showPanels : 1;
    u32 reloadPalette : 1;
    u32 slot1 : 1;
    u32 slot2 : 1;
    u32 slot2Present : 1;
    u32 openingAlarm : 1;
    u32 blink : 1;
    u32 showLogo : 1;
    u32 birthday : 1;
    u32 hidePanels : 1;
#ifdef EXTEND_TVOUT
    u32 tvOutHold : 7;
#endif
#if defined(EXTEND_HOTPLUG) || defined(EXTEND_PASSME)
    u32 legacy : 1;
#endif
};

extern struct BootMenu BootMenu;
#ifdef COMPACT_256
void UpdateDecodingIntro(void);
#endif
extern const struct FocusPoint FocusPositions[7][4];
extern const int FocusCells[4];
extern const short JapaneseFallback[BANNER_LANGUAGES], EnglishFallback[BANNER_LANGUAGES];
extern const short OtherFallback[BANNER_LANGUAGES];
extern const short KoreanFallback[BANNER_LANGUAGES];
extern const short ChineseFallback[BANNER_LANGUAGES];
extern const struct MenuButton MenuButtons[5];
extern const u32 MainBackdrop, IntroBackdrop, SubBackdrop;

int CardButtonState(struct CardButtons *buttons, int index);
int CardButtonPressed(struct CardButtons *buttons, int index);
int CardButtonReleased(struct CardButtons *buttons, int index);
void UpdateCardButtons(struct CardButtons *buttons);
void ResetCardButtons(struct CardButtons *buttons);
void InitMenuFocus(struct BootMenu *menu);
void MoveMenuFocus(struct BootMenu *menu);
void CopyMenuCardTitle(u16 *dst);
#ifdef EXTEND_HOTPLUG
void ShowMenuCardBanner(void);
void UploadPendingMenuIcon(void);
#endif
#if defined(EXTEND_HOTPLUG) || defined(EXTEND_PASSME)
void UpdateMenuCards(void);
#endif
#ifdef EXTEND_PASSME
extern struct CardBanner Slot2Banner;
#ifndef FW_RESIDENT_ABI
void CopyBannerTitle(u16 *dst, const struct CardBanner *banner);
#endif
int UpdateSlot2Mode(int pressed, int held);
int MenuSlot2NdsMode(void);
int LoadMenuSlot2Nds(void);
#endif
void InitBootMenu(void);
void DrawBootMenu(void);
int UpdateBootMenu(void);
void BootMenuVBlank(void);
void BootUiOnLidOpened(void);

#endif
