#ifndef BUTTON_LAYOUTS_H
#define BUTTON_LAYOUTS_H

#include "layout.h"

/* JNBL records start on word boundaries. / 每份 JNBL 布局按字对齐。 */
#define BUTTON_LAYOUT(n) \
    struct { \
        union { char magic[4]; unsigned long tag; }; \
        unsigned short reserved, count; \
        struct ButtonBounds entries[n]; \
    }

struct ButtonLayouts {
    unsigned char reserved[32];
    BUTTON_LAYOUT(7) alarmEditor;
    BUTTON_LAYOUT(6) birthday;
    BUTTON_LAYOUT(2) bootMode;
    BUTTON_LAYOUT(9) dateSettings;
    BUTTON_LAYOUT(2) notices;
    BUTTON_LAYOUT(7) card;
    BUTTON_LAYOUT(2) dialog;
    BUTTON_LAYOUT(12) settingsMenu;
    BUTTON_LAYOUT(6) timeSettings;
    BUTTON_LAYOUT(3) download;
    BUTTON_LAYOUT(1) status;
    BUTTON_LAYOUT(5) calibration;
    BUTTON_LAYOUT(20) network;
    BUTTON_LAYOUT(4) network13;
    BUTTON_LAYOUT(16) themeMenu;
    BUTTON_LAYOUT(7) messageEditor;
    BUTTON_LAYOUT(4) gbaScreen;
#ifdef EXTEND_8_LANGUAGES
    BUTTON_LAYOUT(8) languageMenu;
#else
    BUTTON_LAYOUT(6) languageMenu;
#endif
    BUTTON_LAYOUT(7) nameEditor;
};

#undef BUTTON_LAYOUT

extern struct ButtonLayouts ButtonLayouts;

#endif
