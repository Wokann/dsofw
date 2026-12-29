#include "nitro/mi.h"
#include "system_language.h"
#include "boot_shared.h"
#include "dialog.h"
#include "language_menu.h"
#include "setup_steps.h"
#include "system_frame.h"
#include "ui_flags.h"
#include "messages.h"
#include "text_layouts.h"

#define SUB_DISPLAY (*(volatile u32 *)0x04001000)
#define SUB_BLEND ((volatile u32 *)0x04001050)
#define SUB_ALPHA (*(volatile u16 *)0x04001052)

struct LanguageMenu LanguageMenu;

void SetAlphaBlend(volatile u32 *control, unsigned first, unsigned second, unsigned eva, unsigned evb);

void InitLanguageMenu(void)
{
    volatile u32 clear = 0;
    int i;
    struct TextContext *context;

    MIi_CpuClearFast(clear, &LanguageMenu, sizeof(LanguageMenu));
    LanguageMenu.selected = FindLanguageIndex(SYSTEM_LANGUAGE);
#ifdef EXTEND_8_LANGUAGES
    if (LanguageMenu.selected >= LANGUAGE_OPTION_COUNT)
        LanguageMenu.selected = FindLanguageIndex(ENGLISH);
#endif
    for (i = 0; i < 2; i++) {
        LanguageMenu.tiles[i].visible = 1;
        LanguageMenu.tiles[i].y = 48 << 12;
    }
    LanguageMenu.cursor = LanguageOptions[LanguageMenu.selected].cursor;
    SetAlphaBlend(SUB_BLEND, 0, 1, 0, 16);
    SUB_DISPLAY = (SUB_DISPLAY & ~0x1f00) | 0x1100;
    context = ResetSubTextContext();
    for (i = 0; i < LANGUAGE_OPTION_COUNT; i++) {
        LanguageMenu.tiles[i].blend = 1;
#ifdef EXTEND_8_LANGUAGES
        RenderLayoutText(context, &LanguageMenu.tiles[i].label, &TextLayouts.languageMenu,
                         i, 0xffff, GetMessageInLanguage(LanguageOptions[i].label, FindLanguage(i)), 1, -1);
#else
        InitMessageBox(context, &LanguageMenu.tiles[i].label, &TextLayouts.languageMenu, LanguageOptions[i].label);
#endif
    }
    if (GetFrameState()->allowShortcut) {
        HideSecondChoice();
        SetDialogChoiceText(34, 0);
        ShowFirstChoice();
    } else {
        SetDialogChoiceText(31, 0);
        SetDialogChoiceText(39, 1);
    }
}

int FadeInLanguageMenu(void)
{
    int done = 0;
    if (LanguageMenu.row < LANGUAGE_OPTION_COUNT / 2) {
        if (SlideLanguageRow()) {
            LanguageMenu.frame = 0;
            LanguageMenu.tiles[LanguageMenu.row * 2].blend = 0;
            LanguageMenu.tiles[LanguageMenu.row * 2 + 1].blend = 0;
            LanguageMenu.tiles[LanguageMenu.row * 2].y = 0;
            LanguageMenu.tiles[LanguageMenu.row * 2 + 1].y = 0;
            if (++LanguageMenu.row != LANGUAGE_OPTION_COUNT / 2) {
                LanguageMenu.tiles[LanguageMenu.row * 2].visible = 1;
                LanguageMenu.tiles[LanguageMenu.row * 2 + 1].visible = 1;
                LanguageMenu.tiles[LanguageMenu.row * 2].y = 48 << 12;
                LanguageMenu.tiles[LanguageMenu.row * 2 + 1].y = 48 << 12;
            }
        }
    } else {
        LanguageMenu.frame = 0;
        done = 1;
    }
    DrawLanguageMenu();
    return done;
}

int UpdateLanguageMenu(void)
{
    int next = 0;
    if (LanguageMenu.cursor.x < LanguageOptions[LanguageMenu.selected].cursor.x)
        LanguageMenu.cursor.x += 32;
    else if (LanguageMenu.cursor.x > LanguageOptions[LanguageMenu.selected].cursor.x)
        LanguageMenu.cursor.x -= 32;
    else if (LanguageMenu.cursor.y < LanguageOptions[LanguageMenu.selected].cursor.y)
        LanguageMenu.cursor.y += 12;
    else if (LanguageMenu.cursor.y > LanguageOptions[LanguageMenu.selected].cursor.y)
        LanguageMenu.cursor.y -= 12;

    switch (LanguageMenu.waiting) {
    case 0: HandleLanguageInput(); break;
    case 1: next = UpdateLanguageDialog(); break;
    }
    if (next) {
        DisableChoiceInput();
        SetAlphaBlend(SUB_BLEND, 2, 1, 16, 0);
        if (GetFrameState()->allowShortcut) {
            SetStepTransitionTarget(STEP_INTRO);
            HideFirstChoice();
        }
    }
    DrawLanguageMenu();
    return next;
}

int FadeOutLanguageMenu(void)
{
    int done = 0;
    if (LanguageMenu.frame < 15) {
        int i;
        int alpha = ++LanguageMenu.frame * 16 / 15;
        SUB_ALPHA = (16 - alpha) | (alpha << 8);
        for (i = 0; i < LANGUAGE_OPTION_COUNT; i++)
        #if FW_REGION == INTL && FW_INTL_VERSION < 3
            LanguageMenu.tiles[i].y += 4 << 12;
        #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
            LanguageMenu.tiles[i].y = (unsigned)LanguageMenu.tiles[i].y + (4 << 12);
        #endif
    } else {
        done = 1;
    }
    DrawLanguageMenu();
    return done;
}
