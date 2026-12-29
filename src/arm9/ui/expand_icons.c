#include "settings_navigation.h"

int ExpandIcons(struct Icon *icons, int count)
{
    int i, done = 1;

    for (i = 0; i < count; i++) {
        struct Icon *icon = &icons[i];
        const struct IconInfo *info = icon->info;
        if (icon->pos.y > info->end.y) {
            SHIFT_ICON(icon->pos.y, -);
            done = 0;
        } else if (icon->pos.x < info->end.x) {
            icon->pos.x += 8;
            done = 0;
        } else if (icon->pos.x > info->end.x) {
            icon->pos.x -= 8;
            done = 0;
        }
    }
    return done;
}
