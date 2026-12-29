#include "system_language.h"
#include "boot_shared.h"
#include "ui_sound.h"
#include "dialog.h"
#include "language_menu.h"
#include "system_frame.h"
#include "ui_flags.h"
#include "cell_layouts.h"
#include "ui_controls.h"

#define SUB_ALPHA (*(volatile u16 *)0x04001052)
#define CELLS &MenuCells, &CellLayouts.languageMenu

const struct LanguageOption LanguageOptions[LANGUAGE_OPTION_COUNT] = {
#ifdef EXTEND_8_LANGUAGES
    { {   0,   0 }, 0, 0, 102, 82, 0, -1,  2, -1,  1 },
    { { 128,   0 }, 1, 1, 104, 84, 1, -1,  3,  0, -1 },
    { {   0,  36 }, 2, 2, 103, 83, 2,  0,  4, -1,  3 },
    { { 128,  36 }, 3, 3, 107, 90, 3,  1,  5,  2, -1 },
    { {   0,  72 }, 4, 4, 105, 85, 4,  2,  6, -1,  5 },
    { { 128,  72 }, 5, 5, 106, 86, 5,  3,  7,  4, -1 },
    { {   0, 108 }, 6, 6, 106, 86, 6,  4, -1, -1,  7 },
    { { 128, 108 }, 7, 7, 105, 85, 7,  5, -1,  6, -1 },
#else
    { {   0,  0 }, 1, 2, 102, 82, 0, -1,  2, -1,  1 },
    { { 128,  0 }, 2, 3, 104, 84, 1, -1,  3,  0, -1 },
    { {   0, 48 }, 3, 4, 103, 83, 2,  0,  4, -1,  3 },
    { { 128, 48 }, 4, 5, 107, 90, 3,  1,  5,  2, -1 },
    { {   0, 96 }, 5, 0, 105, 85, 4,  2, -1, -1,  5 },
    { { 128, 96 }, 0, 1, 106, 86, 5,  3, -1,  4, -1 }
#endif
};

/* Flash storage order differs from the two-column menu.
 * 用户设置的语言编号与两列菜单的排列顺序不同。 */
static const struct {
    int language, index;
} LanguageOrder[LANGUAGE_OPTION_COUNT] = {
#if FW_REGION == INTL
    { JAPANESE, 5 },
#endif
    { ENGLISH, 0 }, { GERMAN, 1 }, { FRENCH, 2 }, { SPANISH, 3 },
#ifdef EXTEND_8_LANGUAGES
    { ITALIAN, 4 }, { JAPANESE, 5 }, { CHINESE, 6 }, { KOREAN, 7 },
#elif FW_REGION == INTL || FW_REGION == IQUE
    { ITALIAN, 4 },
    #if FW_REGION == IQUE
        { CHINESE, 5 },
    #endif
#elif FW_REGION == KOR
    { KOREAN, 4 }, { JAPANESE, 5 },
#endif
};

static int NextLanguageScreen(void)
{
    if (GetFrameState()->allowShortcut)
        return 15;
    return 1;
}

int FindLanguageIndex(int language)
{
    int i;
    int index = LANGUAGE_OPTION_COUNT;
    for (i = 0; i < LANGUAGE_OPTION_COUNT; i++) {
        if (language == LanguageOrder[i].language) {
            index = LanguageOrder[i].index;
            break;
        }
    }
    return index;
}

int FindLanguage(int index)
{
    int i;
#if FW_REGION == INTL
    int language = LANGUAGE_OPTION_COUNT;
#elif FW_REGION == IQUE || FW_REGION == KOR
    int language = REGION_LANGUAGE + 1;
#endif
    for (i = 0; i < LANGUAGE_OPTION_COUNT; i++) {
        if (index == LanguageOrder[i].index) {
            language = LanguageOrder[i].language;
            break;
        }
    }
    return language;
}

void DrawLanguageMenu(void)
{
    struct SpriteList *list = GetSubSpriteList();
    struct LanguageTile *selected = &LanguageMenu.tiles[LanguageMenu.selected];
    int i;
    if (selected->visible)
        DrawBlendedCell(list, CELLS, LANGUAGE_OPTION_COUNT, LanguageMenu.cursor.x, LanguageMenu.cursor.y + (selected->y >> 12), selected->blend);

    for (i = 0; i < LANGUAGE_OPTION_COUNT; i++) {
        struct LanguageTile *tile = &LanguageMenu.tiles[i];
        if (tile->visible) {
            const struct LanguageOption *option = &LanguageOptions[i];
            int palette = LanguageMenu.selected == option->index ? 15 : 2;
            DrawMessageSprites(&tile->label, 0, tile->y >> 12, 0, tile->blend);
            DrawCellPaletteMode(list, CELLS, option->cell, 0, tile->y >> 12, palette, tile->blend);
        }
    }
}

int SlideLanguageRow(void)
{
    int done = 0;
    struct LanguageTile *left = &LanguageMenu.tiles[LanguageMenu.row * 2];
    struct LanguageTile *right = &LanguageMenu.tiles[1] + LanguageMenu.row * 2;
    if (++LanguageMenu.frame <= 15 || left->y > 500) {
        if (LanguageMenu.frame <= 15) {
            int alpha = LanguageMenu.frame * 16 / 15;
            SUB_ALPHA = alpha | ((16 - alpha) << 8);
        }
        left->y = left->y * 2500 >> 12;
        right->y = right->y * 2500 >> 12;
    } else {
        EnableChoiceInput();
        left->y = right->y = 0;
        done = 1;
    }
    return done;
}

int UpdateLanguageDialog(void)
{
    int next = 0;
    if (!DialogActive()) {
        if (LanguageMenu.retry) {
            ShowFirstChoice();
            LanguageMenu.retry = 0;
            LanguageMenu.waiting = 0;
        } else {
            int i;
            if (GetFrameState()->allowShortcut)
                HideSecondChoice();
            next = NextLanguageScreen();
            for (i = 0; i < LANGUAGE_OPTION_COUNT; i++)
                LanguageMenu.tiles[i].blend = 1;
        }
    } else if (!DialogClosing() && GetFrameState()->allowShortcut) {
        switch (ReadDialogChoice()) {
        case 1:
            PlayUiSound(SFX_CONFIRM);
            CloseDialog();
            break;
        case 0:
            PlayUiSound(SFX_CANCEL);
            CloseDialog();
            /* No reopens the picker with the new language still in effect.
             * 选择“否”会回到语言选择页，当前语言仍然生效。 */
            LanguageMenu.retry = 1;
            break;
        }
    }
    return next;
}
