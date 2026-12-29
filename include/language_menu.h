#ifndef LANGUAGE_MENU_H
#define LANGUAGE_MENU_H

#include "fixed_math.h"
#include "message_box.h"
#include "user_settings.h"

#ifdef EXTEND_8_LANGUAGES
    enum { LANGUAGE_OPTION_COUNT = 8 };
#else
    enum { LANGUAGE_OPTION_COUNT = LANGUAGE_COUNT };
#endif

struct LanguagePoint {
    short x, y;
};

struct LanguageOption {
    struct LanguagePoint cursor;
    short cell, button, label, notice;
    int index, up, down, left, right;
};

struct LanguageTile {
    int blend, visible;
    fx32 y;
    struct MessageBox label;
};

struct LanguageMenu {
    int frame, row;
    struct LanguagePoint cursor;
    int selected;
    struct LanguageTile tiles[LANGUAGE_OPTION_COUNT];
    int waiting, retry;
};

extern struct LanguageMenu LanguageMenu;
extern const struct LanguageOption LanguageOptions[LANGUAGE_OPTION_COUNT];

void HandleLanguageInput(void);
void DrawLanguageMenu(void);
int SlideLanguageRow(void);
int UpdateLanguageDialog(void);
int FindLanguage(int index);
int FindLanguageIndex(int language);

#endif
