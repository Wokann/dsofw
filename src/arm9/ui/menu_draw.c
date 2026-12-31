#include "dialog.h"
#include "boot_menu.h"
#include "cell_layouts.h"
#include "system_frame.h"
#include "ui_controls.h"
#include "ui_flags.h"


#ifdef NTR
    static const int LightPalettes[2] = { 0, 1 };
#endif
static const int AlarmPalettes[2] = { 0, 1 };
static const int ButtonPalettes[3] = { 2, 3, 4 };

void DrawBootMenu(void)
{
    struct SpriteList *list = GetSubSpriteList();
    int i, y;

    DrawDialogChoices();
    DrawDialogPanel();
    if (BootMenu.alarm.showing) {
        DrawMessageSprites(&BootMenu.alarm.text, 0, 0, 0, 1);
        DrawFixedCell(list, &MenuCells, &CellLayouts.alarm, 0);
    }
    if (BootMenu.updateShades)
        DrawLayoutMode(list, &MenuOverlayCells, BootMenu.layout, 1);
    if (BootMenu.showLogo)
        DrawBootAnimation(&BootMenu.animation, BootMenu.slot1);
    if (!BootMenu.showMenu)
        return;

    for (i = 0; i < 4; i++) {
        struct FocusCorner *corner = &BootMenu.focus.corners[i];
        y = BootMenu.offset + corner->y / 4096;
        if (y > 240)
            y = 240;
        DrawBlendedCell(list, &MenuCells, &CellLayouts.boot, corner->cell,
                        corner->x / 4096, y, 1);
    }
    for (i = 0; i < 5; i++) {
        struct MenuTile *tile = &BootMenu.tiles[i];
        int mode = 1;
        int palette;
    #ifdef EXTEND_PASSME
        int second = i == SLOT2 && Slot2Banner.version;
    #else
        enum { second = 0 };
    #endif
        y = tile->config.y + BootMenu.offset;
        if (y > 128)
            y = 128;
        if (i == BootMenu.action)
            mode = 0;
        if (tile->config.message >= 0)
            DrawMessageSprites(&tile->label, tile->config.x, y, 1, mode);
        switch (CardButtonState(&BootMenu.buttons, tile->config.button)) {
        case BUTTON_DOWN:
        case BUTTON_HELD:
            palette = ButtonPalettes[1];
            break;
        case BUTTON_OUTSIDE:
            palette = ButtonPalettes[2];
            break;
        default:
            palette = ButtonPalettes[0];
            break;
        }
        if (i == SLOT1 || second) {
        #ifdef EXTEND_HOTPLUG
            if (second || BootMenu.banner.version) {
        #else
            if (second || BootMenu.slot1) {
        #endif
                union Sprite sprite;
                sprite.words[0] = (((tile->config.x + 40) & 0x1ff) << 16)
                                | (((y + 79) & 0xff) | (mode << 10) | OBJ_32x32);
                sprite.halves[2] = second ? 0xd7f8 : 0xe7fc;
                AppendSprite(list, &sprite, 0);
            } else {
            #ifdef EXTEND_HOTPLUG
                if (!BootMenu.slot1)
                    palette = 4;
                DrawCellEx(list, &MenuCells, &CellLayouts.boot, 4,
                           tile->config.x, y, palette, mode, 1);
            #else
                palette = 4;
                DrawCellEx(list, &MenuCells, &CellLayouts.boot, 4,
                           tile->config.x, y, 4, mode, 1);
            #endif
            }
        } else if (i == SLOT2) {
            int icon;
            if (!BootMenu.slot2) {
                palette = 4;
                icon = !BootMenu.slot2Present ? 4 : ButtonPalettes[0];
            } else {
                icon = ButtonPalettes[0];
            }
            DrawCellEx(list, &MenuCells, &CellLayouts.boot, 5,
                       tile->config.x, y, icon, mode, 1);
        } else if (i == PICTOCHAT && BootMenu.language == JAPANESE) {
            DrawCellEx(list, &MenuCells, &CellLayouts.boot, 13,
                       tile->config.x, y, palette, mode, 1);
        }
        DrawCellEx(list, &MenuCells, &CellLayouts.boot, tile->config.cell,
                   tile->config.x, y, palette, mode, 1);
    }

    y = BootMenu.offset;
    if (y >= 48)
        y = 48;
    DrawCellEx(list, &MenuCells, &CellLayouts.boot, 8,
        #if defined(NTR)
               0, y, LightPalettes[GetFrameState()->backlightEnabled], 1, 1);
        #elif defined(EXTEND_BACKLIGHT5)
               0, y, GetFrameState()->backlightEnabled, 1, 1);
        #elif defined(USG)
               0, y, 1, 1, 1);
        #endif
    DrawCellEx(list, &MenuCells, &CellLayouts.boot, 7,
               0, y, AlarmPalettes[BootMenu.openingAlarm], 1, 1);
}
