#include "graphics_resources.h"
#include "dialog.h"
#include "graphics_load.h"
#include "messages.h"
#include "settings_pages.h"
#include "ui_controls.h"
#include "ui_flags.h"
#include "user_settings.h"

#define SUB_BLEND_CONTROL (*(volatile u16 *)0x04001050)

u32 GetCellTileSize(const void *resource);

static int DrawSetupDialogs;

void ResetUiStateResources(void)
{
    struct TextContext *context;

    DrawSetupDialogs = 1;
    LoadSubObjPalette(Palette4, 0, Palette5 - Palette4);
    LoadSubObjPalette(Palette6 + USER_SETTINGS->profile.theme * 32, 0x1e0, 32);
    SUB_BLEND_CONTROL = 0;
    ClearRegisteredCallbacks();
    ResetDialogPanel();
    context = ResetSubTextContext();
    InitTextContext(context, GetCellTileSize(&MenuCells));
    InitDialogChoiceText(context);
    InitDialogText(context);
}

void BeginIdleScreen(void)
{
}

void UpdateIdleScreen(void)
{
}

void EndIdleScreen(void)
{
}

void UpdateSetupDialogs(void)
{
    if (DrawSetupDialogs) {
        DrawDialogChoices();
        DrawDialogPanel();
    }
    UpdateDialogChoices();
    UpdateDialogPanel();
}

void SetSetupDialogDrawing(int enabled)
{
    DrawSetupDialogs = enabled;
}
