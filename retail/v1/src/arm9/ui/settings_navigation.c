#include "settings_navigation.h"
#include "dialog.h"
#include "ui_sound.h"

int MoveSelection(struct SettingsMenu *menu)
{
    int moved = 0;

    if (menu->selected->info->up != -1 && KeysPressed(UP)) {
        menu->selected = &menu->icons[menu->selected->info->up];
        moved = 1;
    } else if (menu->selected->info->down != -1 && KeysPressed(DOWN)) {
        menu->selected = &menu->icons[menu->selected->info->down];
        moved = 1;
    } else if (menu->selected->info->left != -1 && KeysPressed(LEFT)) {
        menu->selected = &menu->icons[menu->selected->info->left];
        moved = 1;
    } else if (menu->selected->info->right != -1 && KeysPressed(RIGHT)) {
        menu->selected = &menu->icons[menu->selected->info->right];
        moved = 1;
    }
    if (moved)
        PlayUiSound(SFX_FOCUS);
    return moved;
}

int ConfirmOn(struct SettingsMenu *menu, int index)
{
    if (DialogChoiceSelected(0) && menu->selected == &menu->icons[index])
        return 1;
    return 0;
}

int UpOn(struct SettingsMenu *menu, int index)
{
    if (KeysPressed(UP) && menu->selected == &menu->icons[index])
        return 1;
    return 0;
}

int DownOn(struct SettingsMenu *menu, int index)
{
    if (KeysPressed(DOWN) && menu->selected == &menu->icons[index])
        return 1;
    return 0;
}

void PlanCursorRoute(struct Cursor *cursor, struct Icon *icons, struct Icon *selected)
{
    int i, step;
    struct Icon *previous;

    for (i = 0; i < 4; i++)
        cursor->route[i] = 0;
    cursor->step = 0;
    previous = cursor->target;
    if (!previous) {
        cursor->route[0] = &selected->info->end;
        cursor->target = selected;
        return;
    }
    if (previous->info->group == selected->info->group) {
        cursor->route[0] = &icons[FirstIcon[selected->info->group]].info->end;
        cursor->route[1] = &selected->info->end;
        cursor->target = selected;
        return;
    }
    /* Cross groups through their root icons. / 跨组移动时依次经过两组的主图标。 */
    {
        struct Icon *oldFirst = &icons[FirstIcon[previous->info->group]];
        struct Icon *oldRoot = &icons[RootIcon[previous->info->group]];
        struct Icon *newRoot = &icons[RootIcon[selected->info->group]];
        struct Icon *newFirst = &icons[FirstIcon[selected->info->group]];

        step = 0;
        if (oldRoot != previous)
            cursor->route[step++] = &oldFirst->info->end;
        cursor->route[step] = &oldRoot->info->end;
        cursor->route[step + 1] = &newRoot->info->end;
        if (&icons[RootIcon[selected->info->group]] != selected)
            cursor->route[step + 2] = &newFirst->info->end;
    }
    cursor->target = selected;
}

void MoveCursor(struct Cursor *cursor, struct Icon *icons, struct Icon *selected)
{
    const struct Point *point;
    int done;

    if (cursor->target != selected)
        PlanCursorRoute(cursor, icons, selected);
    if (cursor->step == 4)
        return;
    point = cursor->route[cursor->step];
    if (point) {
        done = 1;
        if (cursor->pos.x < point->x) {
            SHIFT_CURSOR(cursor->pos.x, +);
            done = 0;
        } else if (cursor->pos.x > point->x) {
            SHIFT_CURSOR(cursor->pos.x, -);
            done = 0;
        } else if (cursor->pos.y < point->y) {
            SHIFT_CURSOR(cursor->pos.y, +);
            done = 0;
        } else if (cursor->pos.y > point->y) {
            SHIFT_CURSOR(cursor->pos.y, -);
            done = 0;
        }
        if (done)
            ADVANCE(cursor->step);
    }
}

void UpdateIconColors(struct SettingsMenu *menu)
{
    struct Icon *icon;
    const struct IconInfo *info;
    int first = menu->buttons.first;
    int current = menu->buttons.current;
    enum {
        OPENING_MASK = 1 | (1 << (OPEN_CLOCK - OPEN_OPTIONS)) |
                       (1 << (OPEN_PROFILE - OPEN_OPTIONS))
    };
    int grouped = 1;
    int i;

    /* Keep the target group highlighted while the previous group closes.
     * 旧分组收起时，维持目标分组的高亮。 */
    if ((unsigned)(menu->state - OPEN_OPTIONS) > CLOSE_PROFILE - OPEN_OPTIONS) {
        int opening = 0;
        unsigned next = menu->pending - OPEN_OPTIONS;
        if (next <= OPEN_PROFILE - OPEN_OPTIONS && ((1 << next) & OPENING_MASK))
            opening = 1;
        if (!opening)
            grouped = 0;
    }

    for (i = 0; i < 4; i++) {
        icon = &menu->icons[i];
        info = icon->info;
        icon->pressed = 0;
        if (first == current && current == icon->info->button) {
            icon->palette = SettingsPalettes[info->group].pressed;
        } else if (first == icon->info->button) {
            icon->palette = SettingsPalettes[info->group].pressed;
            icon->pressed = 1;
        } else if (grouped) {
            if (icon->info->group == menu->selected->info->group)
                icon->palette = SettingsPalettes[info->group].active;
            else
                icon->palette = SettingsPalettes[info->group].dim;
        } else {
            icon->palette = SettingsPalettes[info->group].normal;
        }
    }
    for (i = 0; i < 10; i++) {
        icon = &menu->icons[4] + i;
        info = icon->info;
        icon->pressed = 0;
        if (first == current && current == icon->info->button) {
            icon->palette = SettingsPalettes[info->group].pressed;
        } else if (first == icon->info->button) {
            icon->palette = SettingsPalettes[info->group].pressed;
            icon->pressed = 1;
        } else {
            icon->palette = SettingsPalettes[info->group].normal;
        }
    }
}
