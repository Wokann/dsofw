#include "nitro/mi.h"
#include "arm9/cache.h"
#include "graphics_resources.h"
#include "ui_sound.h"
#include "boot_shared.h"
#include "button_layouts.h"
#include "cell_layouts.h"
#include "dialog.h"
#include "fixed_math.h"
#include "graphics_load.h"
#include "input.h"
#include "message_box.h"
#include "messages.h"
#include "settings_pages.h"
#include "system_frame.h"
#include "text_layouts.h"
#include "ui_controls.h"
#include "ui_flags.h"
#include "user_settings.h"

#define SUB_DISPLAY (*(volatile u32 *)0x04001000)
#define SUB_BLEND ((volatile u32 *)0x04001050)
#define SUB_ALPHA (*(volatile u16 *)0x04001052)
#define SUB_BG1 (*(volatile u16 *)0x0400100a)
#define SUB_BG2 (*(volatile u16 *)0x0400100c)
#define SUB_SCROLL1 (*(volatile u32 *)0x04001014)
#define SUB_SCROLL2 (*(volatile u32 *)0x04001018)

enum { RIGHT = 16, LEFT = 32, UP = 64, DOWN = 128 };
enum { COLORS = 16 };

struct Point {
    short x, y;
};

struct Swatch {
    struct Point position;
    int button, palette, tile;
};

static const struct Swatch Swatches[COLORS] = {
    { {  0,  0 },  0, 12, 69 }, { { 32,  0 },  1, 12, 70 },
    { { 64,  0 },  2, 12, 71 }, { { 96,  0 },  3, 12, 72 },
    { {  0, 32 },  4, 12, 73 }, { { 32, 32 },  5, 12, 74 },
    { { 64, 32 },  6, 12, 75 }, { { 96, 32 },  7, 12, 76 },
    { {  0, 64 },  8, 13, 77 }, { { 32, 64 },  9, 13, 78 },
    { { 64, 64 }, 10, 13, 79 }, { { 96, 64 }, 11, 13, 80 },
    { {  0, 96 }, 12, 13, 81 }, { { 32, 96 }, 13, 13, 82 },
    { { 64, 96 }, 14, 13, 83 }, { { 96, 96 }, 15, 13, 84 }
};

/* Reveal the swatches clockwise from the top left. Clear them in reverse.
 * 从左上角顺时针逐圈显示色块，退出时按相反顺序清除。 */
static const short Spiral[COLORS] = {
    0, 1, 2, 3, 7, 11, 15, 14, 13, 12, 8, 4, 5, 6, 10, 9
};

static struct {
    int frame, count, phase, showCursor, saved, selected, updatePalette;
    fx32 y;
    struct Point cursor;
    int waiting;
    struct MessageBox heading;
} ThemeMenu;

void SetAlphaBlend(volatile u32 *control, unsigned first, unsigned second, unsigned eva, unsigned evb);
void SetStepTransitionTarget(int step);
void StartStepAnimationBefore(int step);
void SaveUserSettings(struct UserSettings *settings);
void ClearSubTilemap(void);
void UploadSubTilemap(int layer);
u16 *GetSubTilemap(void);

static int NextThemeScreen(void)
{
    return GetFrameState()->allowShortcut ? 11 : 1;
}

static int PreviousThemeScreen(void)
{
    return GetFrameState()->allowShortcut ? 7 : 1;
}

static void UploadThemeMenu(void)
{
    UploadSubTilemap(2);
    LoadSubBg2Tilemap(BgMap1, 0, (u32)BgMap1_End - (u32)BgMap1);
    if (ThemeMenu.updatePalette) {
        /* Both engines use palette bank 15 for backgrounds and sprites.
         * 两个引擎的背景与精灵都用第 15 号调色板显示主题色。 */
        LoadMainBgPalette(Palette6 + ThemeMenu.selected * 32, 0x1e0, 32);
        LoadSubBgPalette(Palette6 + ThemeMenu.selected * 32, 0x1e0, 32);
        LoadMainObjPalette(Palette6 + ThemeMenu.selected * 32, 0x1e0, 32);
        LoadSubObjPalette(Palette6 + ThemeMenu.selected * 32, 0x1e0, 32);
        ThemeMenu.updatePalette = 0;
    }
}

static void MoveThemeCursor(void)
{
    const struct Point *target = &Swatches[ThemeMenu.selected].position;
    if (ThemeMenu.cursor.x < target->x)
        ThemeMenu.cursor.x += 8;
    else if (ThemeMenu.cursor.x > target->x)
        ThemeMenu.cursor.x -= 8;
    else if (ThemeMenu.cursor.y < target->y)
        ThemeMenu.cursor.y += 8;
    else if (ThemeMenu.cursor.y > target->y)
        ThemeMenu.cursor.y -= 8;
}

static void DrawThemeMenu(void)
{
    if (ThemeMenu.showCursor) {
        DrawMessageSprites(&ThemeMenu.heading, 0, 0, 0, 1);
        DrawBlendedCell(GetSubSpriteList(), &MenuCells, &CellLayouts.themeMenu,
                        0, ThemeMenu.cursor.x, ThemeMenu.cursor.y, 1);
    }
    SUB_SCROLL2 = ((u32)-(ThemeMenu.y >> 12) << 16) & 0x01ff0000;
}

static void UpdateThemePreview(void)
{
    int x, y;
    u16 *map = BgMap1;
    /* Keep the flip bits of the 4 by 4 preview while replacing its tile and palette.
     * 预览区域为 4×4 个图块，替换图块和调色板时保留翻转位。 */
    for (y = 12; y < 16; y++) {
        for (x = 24; x < 28; x++) {
            map[x + y * 32] &= 0x0c00;
            map[x + y * 32] |= Swatches[ThemeMenu.selected].palette << 12;
            map[x + y * 32] |= Swatches[ThemeMenu.selected].tile;
        }
        CleanDataCacheRange(map + y * 32 + 24, 8);
    }
}

static void HandleThemeInput(void)
{
    int button = -1;
    if (GetTouchState() == 1) {
        int x = GetTouchX();
        int y = GetTouchY();
        button = HitTestButtons(&ButtonLayouts.themeMenu, x, y);
    }
    if (button >= 0) {
        int i;
        for (i = 0; i < COLORS; i++) {
            if (button == Swatches[i].button) {
                ThemeMenu.selected = i;
                ThemeMenu.updatePalette = 1;
            }
        }
    } else if (KeysPressed(UP)) {
        if (ThemeMenu.selected >= 4) {
            ThemeMenu.selected -= 4;
            ThemeMenu.updatePalette = 1;
        }
    } else if (KeysPressed(DOWN)) {
        if (ThemeMenu.selected < 12) {
            ThemeMenu.selected += 4;
            ThemeMenu.updatePalette = 1;
        }
    } else if (KeysPressed(LEFT)) {
        if (ThemeMenu.selected % 4 != 0) {
            ThemeMenu.selected--;
            ThemeMenu.updatePalette = 1;
        }
    } else if (KeysPressed(RIGHT)) {
        if (ThemeMenu.selected % 4 != 3) {
            ThemeMenu.selected++;
            ThemeMenu.updatePalette = 1;
        }
    }
    if (ThemeMenu.updatePalette) {
        PlayUiSound(SFX_FOCUS);
        UpdateThemePreview();
    }
    if (DialogChoiceSelected(0)) {
        PlayUiSound(SFX_CONFIRM);
        BOOT_SHARED->settingsInvalid = 0;
        USER_SETTINGS->profile.theme = ThemeMenu.selected;
        SaveUserSettings(USER_SETTINGS);
        ShowDialog(79, 0);
        if (GetFrameState()->allowShortcut)
            StartStepAnimationBefore(6);
        ThemeMenu.saved = 1;
        ThemeMenu.waiting = 1;
        HideFirstChoice();
        HideSecondChoice();
    } else if (DialogChoiceSelected(1)) {
        PlayUiSound(SFX_CANCEL);
        if (GetFrameState()->allowShortcut)
            StartStepAnimationBefore(4);
        ThemeMenu.selected = USER_SETTINGS->profile.theme;
        ThemeMenu.updatePalette = 1;
        ThemeMenu.saved = 0;
        ThemeMenu.waiting = 1;
    }
}

static int UpdateThemeDialog(void)
{
    int next = 0;
    if (!DialogActive()) {
        if (ThemeMenu.saved)
            next = NextThemeScreen();
        else
            next = PreviousThemeScreen();
        SetAlphaBlend(SUB_BLEND, 0, 4, 16, 0);
    }
    return next;
}

void InitThemeMenu(void)
{
    volatile u32 clear = 0;
    MIi_CpuClearFast(clear, &ThemeMenu, sizeof(ThemeMenu));
    ThemeMenu.selected = USER_SETTINGS->profile.theme;
    ThemeMenu.cursor = Swatches[ThemeMenu.selected].position;
    ThemeMenu.y = 48 << 12;
    SUB_BG1 = (SUB_BG1 & 0x43) | 0x310;
    SUB_BG1 = (SUB_BG1 & ~3) | 1;
    SUB_SCROLL1 = 8 << 16;
    SUB_BG2 = (SUB_BG2 & 0x43) | 0x910;
    SUB_BG2 = (SUB_BG2 & ~3) | 2;
    SUB_SCROLL2 = 0;
    ClearSubTilemap();
    UploadSubTilemap(2);
    UpdateThemePreview();
    SUB_DISPLAY = (SUB_DISPLAY & ~0x1f00) | 0x1500;
    SetAlphaBlend(SUB_BLEND, 4, 1, 0, 16);
    RegisterCallback(UploadThemeMenu);
    InitMessageBox(ResetSubTextContext(), &ThemeMenu.heading, &TextLayouts.themeMenu, 16);
    if (GetFrameState()->allowShortcut) {
        ShowFirstChoice();
        ShowSecondChoice();
        SetDialogChoiceText(31, 0);
        SetDialogChoiceText(38, 1);
        SetStepTransitionTarget(5);
    } else {
        SetDialogChoiceText(31, 0);
        SetDialogChoiceText(39, 1);
    }
}

static int FadeIn(void)
{
    int done = 0;
    if (++ThemeMenu.frame <= 15) {
        int alpha = ThemeMenu.frame * 16 / 15;
        SUB_ALPHA = alpha | ((16 - alpha) << 8);
    } else {
        done = 1;
    }
    return done;
}

static int FadeOut(void)
{
    int done = 0;
    if (++ThemeMenu.frame <= 15) {
        int alpha = ThemeMenu.frame * 16 / 15;
        SUB_ALPHA = (16 - alpha) | (alpha << 8);
    } else {
        done = 1;
    }
    return done;
}

static int SlideThemeMenu(void)
{
    int done = 0;
    if (ThemeMenu.y > 500)
        ThemeMenu.y = ThemeMenu.y * 2500 >> 12;
    else {
        ThemeMenu.y = 0;
        done = 1;
    }
    return done;
}

static int ShowSwatch(void)
{
    int index, x, y, tile;
    u16 *map = GetSubTilemap();
    if (ThemeMenu.count == COLORS)
        return 1;
    index = Spiral[ThemeMenu.count];
    x = (Swatches[index].position.x >> 3) + 4;
    y = (Swatches[index].position.y >> 3) + 6;
    tile = (Swatches[index].palette << 12) | Swatches[index].tile;
    map[x + y * 32] |= tile;
    map[x + y * 32 + 1] |= tile;
    map[x + (y + 1) * 32] |= tile;
    map[x + (y + 1) * 32 + 1] |= tile;
    CleanDataCacheRange(map + y * 32 + x, 4);
    CleanDataCacheRange(map + (y + 1) * 32 + x, 4);
    ThemeMenu.count++;
    return 0;
}

static int HideSwatch(void)
{
    int index, x, y;
    u16 *map = GetSubTilemap();
    if (ThemeMenu.count == COLORS)
        return 1;
    index = Spiral[15 - ThemeMenu.count];
    x = (Swatches[index].position.x >> 3) + 4;
    y = (Swatches[index].position.y >> 3) + 6;
    map[x + y * 32] = 0;
    map[x + y * 32 + 1] = 0;
    map[x + (y + 1) * 32] = 0;
    map[x + (y + 1) * 32 + 1] = 0;
    CleanDataCacheRange(map + y * 32 + x, 4);
    CleanDataCacheRange(map + (y + 1) * 32 + x, 4);
    ThemeMenu.count++;
    return 0;
}

int FadeInThemeMenu(void)
{
    int done = 0;
    int faded, moved;
    switch (ThemeMenu.phase) {
    case 0:
        faded = FadeIn();
        moved = SlideThemeMenu();
        if (faded && moved) {
            SUB_DISPLAY = (SUB_DISPLAY & ~0x1f00) | 0x1700;
            SetAlphaBlend(SUB_BLEND, 0, 4, 0, 16);
            ThemeMenu.phase++;
            ThemeMenu.frame = 0;
            ThemeMenu.showCursor = 1;
        }
        break;
    case 1:
        faded = FadeIn();
        moved = ShowSwatch();
        if (faded && moved) {
            EnableChoiceInput();
            ThemeMenu.frame = 0;
            ThemeMenu.phase = 0;
            ThemeMenu.count = 0;
            done = 1;
        }
        break;
    }
    DrawThemeMenu();
    return done;
}

int UpdateThemeMenu(void)
{
    int next = 0;
    MoveThemeCursor();
    switch (ThemeMenu.waiting) {
    case 0: HandleThemeInput(); break;
    case 1: next = UpdateThemeDialog(); break;
    }
    DrawThemeMenu();
    if (next)
        DisableChoiceInput();
    return next;
}

int FadeOutThemeMenu(void)
{
    int done = 0;
    switch (ThemeMenu.phase) {
    case 0:
        {
            int faded = FadeOut();
            int cleared = HideSwatch();
            if (faded && cleared) {
                SUB_DISPLAY = (SUB_DISPLAY & ~0x1f00) | 0x1500;
                ThemeMenu.phase++;
                ThemeMenu.frame = 0;
                ThemeMenu.showCursor = 0;
            }
        }
        break;
    case 1:
        SetAlphaBlend(SUB_BLEND, 4, 1, 16, 0);
        ThemeMenu.phase++;
        break;
    case 2:
        if (FadeOut())
            done = 1;
        ThemeMenu.y += 4 << 12;
        break;
    }
    DrawThemeMenu();
    if (done)
        SUB_DISPLAY = (SUB_DISPLAY & ~0x1f00) | 0x1100;
    return done;
}
