#ifndef SETTINGS_NAVIGATION_H
#define SETTINGS_NAVIGATION_H

#include "input.h"

enum { RIGHT = 16, LEFT = 32, UP = 64, DOWN = 128 };
enum { OPTIONS, CLOCK, PROFILE, TOUCH };
enum {
    ROOT, ARRIVING,
    OPEN_OPTIONS, IN_OPTIONS, CLOSE_OPTIONS,
    OPEN_CLOCK, IN_CLOCK, CLOSE_CLOCK,
    OPEN_PROFILE, IN_PROFILE, CLOSE_PROFILE,
    CALIBRATING, CONFIRM_QUIT, POWER_DOWN
};

#if FW_REGION == INTL && FW_INTL_VERSION < 3
    #define ADVANCE(value) ((value)++)
    #define SHIFT_ICON(value, op) ((value) op##= 8)
    #define SHIFT_CURSOR(value, op) SHIFT_ICON(value, op)
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    #define ADVANCE(value) ((value) = (unsigned)(value) + 1)
    #define SHIFT_ICON(value, op) ((value) = *(volatile short *)&(value) op 8)
    #define SHIFT_CURSOR(value, op) ((value) = (value) op 8)
#endif

struct Point {
    short x, y;
};

struct IconInfo {
    int cell, button;
    struct Point start, end;
    int group, up, down, left, right;
};

struct Icon {
    const struct IconInfo *info;
    struct Point pos;
    int palette, visible, pressed;
};

struct Cursor {
    struct Point pos;
    struct Icon *target;
    const struct Point *route[4];
    int step, visible;
};

struct SettingsMenu {
    struct Icon icons[14];
    int frame, offset, state, pending;
    struct TouchButtons buttons;
    struct Cursor cursor;
    struct Icon *selected;
    int entered, exiting;
};

struct IconPalette {
    unsigned short normal, pressed, active, dim;
};

extern const struct IconPalette SettingsPalettes[];
extern const int RootIcon[];
extern const int FirstIcon[];

int ExpandIcons(struct Icon *icons, int count);
int MoveSelection(struct SettingsMenu *menu);
int ConfirmOn(struct SettingsMenu *menu, int index);
int UpOn(struct SettingsMenu *menu, int index);
int DownOn(struct SettingsMenu *menu, int index);
void PlanCursorRoute(struct Cursor *cursor, struct Icon *icons, struct Icon *selected);
void MoveCursor(struct Cursor *cursor, struct Icon *icons, struct Icon *selected);
void UpdateIconColors(struct SettingsMenu *menu);

#endif
