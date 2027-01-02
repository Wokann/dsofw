#include "system_language.h"
#include "ui_sound.h"
#include "button_layouts.h"
#include "input.h"
#include "boot_shared.h"
#include "dialog.h"
#include "language_menu.h"
#include "setup_steps.h"
#include "system_frame.h"
#include "ui_flags.h"
#include "messages.h"
#include "layout.h"

enum { RIGHT = 16, LEFT = 32, UP = 64, DOWN = 128 };
void SaveUserSettings(struct UserSettings *settings);
void RefreshMenuPanels(void);

/* Each direction is a column in the option table. / 每个方向对应选项表中的一列。 */
#define NEIGHBOR(direction) \
    (*(const int *)((unsigned)&LanguageOptions[0].direction + LanguageMenu.selected * sizeof(*LanguageOptions)))
void HandleLanguageInput(void)
{
    int i, next, button = -1;
    struct FrameState *state = GetFrameState();
    int previous = LanguageMenu.selected;

    if (GetTouchState() == 1) {
        int x = GetTouchX();
        int y = GetTouchY();
        button = HitTestButtons(&ButtonLayouts.languageMenu, x, y);
    }
    for (i = 0; i < LANGUAGE_OPTION_COUNT; i++) {
        if (button == LanguageOptions[i].button)
            LanguageMenu.selected = LanguageOptions[i].index;
    }

    if (KeysPressed(UP) && (next = NEIGHBOR(up)) != -1)
        LanguageMenu.selected = next;
    else if (KeysPressed(DOWN) && (next = NEIGHBOR(down)) != -1)
        LanguageMenu.selected = next;
    else if (KeysPressed(LEFT) && (next = NEIGHBOR(left)) != -1)
        LanguageMenu.selected = next;
    else if (KeysPressed(RIGHT) && (next = NEIGHBOR(right)) != -1)
        LanguageMenu.selected = next;
    if (previous != LanguageMenu.selected)
        PlayUiSound(SFX_FOCUS);

    if (DialogChoiceSelected(0)) {
        int language = FindLanguage(LanguageMenu.selected);
        BOOT_SHARED->settingsInvalid = 0;

    #if FW_REGION == INTL
        USER_SETTINGS->language = language;
    #elif FW_REGION == IQUE
        ExtendedLanguage.language = language;
        ExtendedLanguage.supported = SUPPORTED_LANGUAGES;
        if (language == CHINESE)
            USER_SETTINGS->language = ENGLISH;
        else
            USER_SETTINGS->language = language;
    #elif FW_REGION == KOR
        ExtendedLanguage.language = language;
        ExtendedLanguage.supported = SUPPORTED_LANGUAGES;
        if (language >= CHINESE)
        #ifdef EXTEND_8_LANGUAGES
            USER_SETTINGS->language = language == CHINESE ? JAPANESE : ENGLISH;
        #else
            USER_SETTINGS->language = ENGLISH;
        #endif
        else
            USER_SETTINGS->language = language;
    #endif

        SaveUserSettings(USER_SETTINGS);
        SetMessageLanguage(language);
        RefreshMenuPanels();
        if (state->allowShortcut) {
            RefreshDialogChoices();
            ShowDialog(68, 2);
            LanguageMenu.waiting = 1;
        } else {
            ShowDialog(LanguageOptions[LanguageMenu.selected].notice, 0);
            LanguageMenu.waiting = 1;
        }
        HideFirstChoice();
        HideSecondChoice();
        PlayUiSound(SFX_CONFIRM);
    }
    if (DialogChoiceSelected(1)) {
        PlayUiSound(SFX_CANCEL);
        if (!state->allowShortcut)
            LanguageMenu.waiting = 1;
    }
}

