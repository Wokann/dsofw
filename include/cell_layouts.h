#ifndef CELL_LAYOUTS_H
#define CELL_LAYOUTS_H

#include "layout.h"

#define CELL_LAYOUT(count_) \
    struct { \
        char magic[4]; \
        unsigned short reserved, count; \
        struct CellEntry entries[count_]; \
    }

struct CellLayouts {
    CELL_LAYOUT(20) alarmEditor;
    CELL_LAYOUT(16) birthday;
    CELL_LAYOUT(5) bootMode;
    CELL_LAYOUT(19) dateSettings;
    CELL_LAYOUT(4) notices;
    CELL_LAYOUT(14) boot;
    CELL_LAYOUT(5) dialog;
    CELL_LAYOUT(1) alarm;
    CELL_LAYOUT(16) settingsMenu;
    CELL_LAYOUT(19) timeSettings;
    CELL_LAYOUT(8) wireless;
    CELL_LAYOUT(11) setup;
    CELL_LAYOUT(23) status;
    CELL_LAYOUT(7) calibration;
    CELL_LAYOUT(33) menuIcons;
    CELL_LAYOUT(22) pageIcons;
    CELL_LAYOUT(13) network;
    CELL_LAYOUT(5) themeMenu;
    CELL_LAYOUT(42) messageEditor;
    CELL_LAYOUT(5) gbaScreen;
#ifdef EXTEND_8_LANGUAGES
    CELL_LAYOUT(9) languageMenu;
#else
    CELL_LAYOUT(7) languageMenu;
#endif
    CELL_LAYOUT(13) card;
    CELL_LAYOUT(14) clock;
    CELL_LAYOUT(11) info;
    CELL_LAYOUT(26) nameEditor;
};

extern const struct CellLayouts CellLayouts;

struct HealthCells {
    CELL_LAYOUT(1) french;
    CELL_LAYOUT(1) german;
    CELL_LAYOUT(1) italian;
#ifdef EXTEND_8_LANGUAGES
    CELL_LAYOUT(1) chinese;
    CELL_LAYOUT(1) korean;
#endif
    CELL_LAYOUT(1) primary;
    CELL_LAYOUT(1) spanish;
    CELL_LAYOUT(1) english;
};

extern const struct HealthCells HealthCells;

#undef CELL_LAYOUT

#endif
