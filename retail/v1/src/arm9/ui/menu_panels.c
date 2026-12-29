#include "nitro/mi.h"
#include "arm9/cache.h"
#include "text_chars.h"
#include "color.h"
#include "graphics_resources.h"
#include "bg_control.h"
#include "dma.h"
#include "download_list.h"
#include "graphics_load.h"
#include "button_layouts.h"
#include "cell_layouts.h"
#include "message_box.h"
#include "messages.h"
#include "rtc.h"
#include "text_layouts.h"
#include "ui_controls.h"
#include "user_settings.h"
#include "utf16.h"

#define MAIN_DISPLAY (*(volatile u32 *)0x04000000)
#define MAIN_BLEND ((volatile u16 *)0x04000050)
#define BG1_SCROLL (*(volatile u32 *)0x04000014)
#define BG2_SCROLL (*(volatile u32 *)0x04000018)
#define BG3_SCROLL (*(volatile u32 *)0x0400001c)

enum AlarmPhase {
    MENU, CLOSE_MENU, OPEN_ALARM, ALARM, CLOSE_ALARM, OPEN_MENU
};

struct AlarmPanel {
    int phase;
    int elapsed;
    struct MessageBox labels[2];
    struct MessageBox direction, interval;
    int frame;
};

struct PanelStack {
    int mode;
    short step, frame;
    int visible;
    struct MessageBox title[3], detail[3];
};

/* The stack lists the modes still visible behind the selected panel.
 * stack 从底层到顶层记录当前可见的面板编号。 */
struct PanelMode {
    u16 depth, title, detail;
    u16 stack[3];
    short palette;
};

static const int AlarmDigits[] = { 10, 9, 8, 7, 6, 5, 4, 3, 2, 1 };

static const struct PanelMode PanelModes[] = {
    { 0, 149, 127, {  0,  0,  0 }, -1 },
    { 2, 138, 116, { 14,  1,  0 },  6 },
    { 2, 145, 123, { 14,  2,  0 },  9 },
    { 2, 134, 112, { 14,  3,  0 }, 12 },
    { 2, 143, 121, { 14,  4,  0 },  0 },
    { 3, 139, 117, { 14,  1,  5 },  6 },
    { 3, 141, 119, { 14,  1,  6 },  6 },
    { 3, 140, 118, { 14,  1,  7 },  6 },
    { 3, 142, 120, { 14,  1,  8 },  6 },
    { 3, 146, 124, { 14,  2,  9 },  9 },
    { 3, 147, 125, { 14,  2, 10 },  9 },
    { 3, 148, 126, { 14,  2, 11 },  9 },
    { 3, 136, 114, { 14,  3, 12 }, 12 },
    { 3, 137, 115, { 14,  3, 13 }, 12 },
    { 1, 144, 122, { 14,  0,  0 },  2 },
    { 1, 133, 111, { 15,  0,  0 }, -1 },
    { 3, 135, 113, { 14,  3, 16 }, 12 },
    { 2, 133, 111, { 15, 17,  0 }, -1 },
};

int GetDownloadSignal(void);
int GetPlayerPanelHeight(void);

static u16 Backdrop;
static int PanelFadeFrame;
static unsigned PanelLayers;
static int FadeActive, FadeFrame, PanelsEnabled, FadeSecondStage;
static struct AlarmPanel AlarmPanel;
static struct PanelStack Panels;

void SetBrightnessBlend(volatile u16 *control, unsigned targets, int amount);
void ReadCurrentTime(struct Time *time);
void ShowStatusBar(void);
void UpdateStatusBar(void);
void DrawPlayerPanel(void);
void UpdateCalendarDisplay(void);
void UpdateAnalogClock(void);
int GetPanelOffset(void);
void RefreshCalendar(void);
void RefreshPanelMessages(void);
void DrawPanelStack(void);
void ChangePanelMode(int mode);
void InitPanelMessages(void);

static int GetAlarmBrightness(void);
static int IsAlarmPanelVisible(void);
static void ApplyPanelLayers(struct AlarmPanel *panel);
static void UpdateAlarmPanel(struct AlarmPanel *panel);
static void FormatAlarmInterval(u16 *text, int elapsed);

#define MAIN_ALPHA (*(volatile u16 *)0x04000052)
#define MAIN_BG(n) (*(volatile u16 *)(0x04000008 + 2 * (n)))
#define BG0_SCROLL (*(volatile u32 *)0x04000010)

void SetAlphaBlend(volatile u32 *control, unsigned first, unsigned second, unsigned eva, unsigned evb);
void SetupStatusBar(void);
void InitCalendar(void);
void InitClockHands(void);
void InitPlayerPanel(void);
void OpenPlayerPanel(const struct DownloadHost *host);
void ClosePlayerPanel(void);

static void InitPanelGraphics(void);

#if FW_REGION == KOR
int GetPanelStep(void)
{
    return Panels.step;
}
#endif

void InitMenuPanels(void);
void SetupMenuPanels(void)
{
    LoadMainObjPalette(Palette5, 0, (u32)Palette6 - (u32)Palette5);
    InitMenuPanels();
}

void ResetPanelMessages(void)
{
    InitPanelMessages();
}

void SetAlarmDisplay(int on)
{
    AlarmPanel.phase = on ? CLOSE_MENU : CLOSE_ALARM;
    if (on) {
        AlarmPanel.elapsed = 0;
        DrawMessage(&AlarmPanel.labels[0], &TextLayouts.info, 154);
        DrawMessage(&AlarmPanel.labels[1], &TextLayouts.info, 159);
    }
}

void SetPanelMode(int mode)
{
    ChangePanelMode(mode);
}

int GetPanelMode(void)
{
    return Panels.mode;
}

void UpdateMenuPanels(void)
{
    if (PanelsEnabled) {
        if (PanelFadeFrame < 16) {
            PanelFadeFrame++;
            SetBrightnessBlend(MAIN_BLEND, 31, 16 - PanelFadeFrame * 16 / 16);
            if (PanelFadeFrame == 16) {
                *MAIN_BLEND = 0;
                ShowStatusBar();
            }
        }
        UpdateAlarmPanel(&AlarmPanel);
        if (!IsAlarmPanelVisible()) {
            UpdateStatusBar();
            DrawPlayerPanel();
            DrawPanelStack();
            UpdateCalendarDisplay();
            UpdateAnalogClock();
        }
    }
}

void RefreshMenuPanels(void)
{
    if (PanelsEnabled) {
        RefreshCalendar();
        RefreshPanelMessages();
    }
}

void ApplyMenuPanels(void)
{
    if (PanelsEnabled) {
        BG1_SCROLL = ((u32)-GetPanelOffset() << 16) & 0x1ff0000;
        BG2_SCROLL = ((u32)-GetPanelOffset() << 16) & 0x1ff0000;
        BG3_SCROLL = ((u32)-GetPanelOffset() << 16) & 0x1ff0000;
        ApplyPanelLayers(&AlarmPanel);
    }
}

void SetAlarmIndicator(int elapsed)
{
    AlarmPanel.elapsed = elapsed;
}

void InitAlarmPanel(struct AlarmPanel *panel)
{
    struct TextContext *ctx = ResetMainTextContext();
    panel->phase = MENU;
    panel->elapsed = 0;
    InitMessageBox(ctx, &panel->labels[0], &TextLayouts.info, 158);
    DrawMessage(&panel->labels[0], &TextLayouts.info, 154);
    InitMessageBox(ctx, &panel->labels[1], &TextLayouts.info, 158);
    DrawMessage(&panel->labels[1], &TextLayouts.info, 159);
    InitMessageBox(ctx, &panel->direction, &TextLayouts.info, 158);
    InitMessageBox(ctx, &panel->interval, &TextLayouts.info, 158);
    DrawMessage(&panel->interval, &TextLayouts.info, 155);
}

static void FormatAlarmInterval(u16 *text, int elapsed)
{
    struct Time time;
    const struct AlarmSettings *settings = &USER_SETTINGS->alarm;
    u32 now, alarm, delta, hours, minutes;

    ReadCurrentTime(&time);
    now = time.second + (time.minute + time.hour * 60) * 60;
    alarm = (settings->minute + settings->hour * 60) * 60;
    /* Wrap at midnight in either direction. / 倒计时和已过时间都按午夜回绕。 */
    if (!elapsed)
        delta = now <= alarm ? alarm - now : 86400 - (now - alarm);
    else
        delta = alarm <= now ? now - alarm : 86400 - (alarm - now);
    hours = delta / 3600;
    delta -= hours * 3600;
    minutes = delta / 60;
    delta -= minutes * 60;
    text = WriteTwoDigits(text, hours);
    *text++ = TEXT_COLON;
    text = WriteTwoDigits(text, minutes);
    *text++ = TEXT_COLON;
    WriteTwoDigits(text, delta);
}

static void UpdateAlarmPanel(struct AlarmPanel *panel)
{
    struct Time time;
    u16 text[10];
    int h1, h2, m1, m2, ah1, ah2, am1, am2, i;
    const struct AlarmSettings *settings = &USER_SETTINGS->alarm;

    /* MENU and ALARM hold the current view. Each transition lasts 16 frames.
     * 菜单和闹钟各有一个停留状态，切换时淡出和淡入各占 16 帧。 */
    if (panel->frame < 16) {
        if (panel->phase != MENU && panel->phase != ALARM)
            panel->frame++;
        if (panel->frame == 16) {
            panel->frame = 0;
            if (++panel->phase == 6)
                panel->phase = MENU;
        }
    }
    if (IsAlarmPanelVisible()) {
        FormatAlarmInterval(text, panel->elapsed);
        DrawMessageText(&panel->interval, text);
        if (panel->elapsed == 0)
            DrawMessageText(&panel->direction, GetMessage(156));
        else
            DrawMessageText(&panel->direction, GetMessage(157));

        ReadCurrentTime(&time);
        h1 = time.hour / 10;
        h2 = time.hour % 10;
        m1 = time.minute / 10;
        m2 = time.minute % 10;
        ah1 = settings->hour / 10;
        ah2 = settings->hour % 10;
        am1 = settings->minute / 10;
        am2 = settings->minute % 10;

        for (i = 0; i < 2; i++)
            DrawMessageSprites(&panel->labels[i], 0, 0, 0, 1);
        DrawMessageSprites(&panel->direction, 0, 0, 0, 1);
        DrawMessageSprites(&panel->interval, 0, 0, 0, 1);

        DrawCell(GetMainSpriteList(), &MenuCells, &CellLayouts.info, AlarmDigits[h1], 62, 32);
        DrawCell(GetMainSpriteList(), &MenuCells, &CellLayouts.info, AlarmDigits[h2], 93, 32);
        DrawCell(GetMainSpriteList(), &MenuCells, &CellLayouts.info, 0, 116, 32);
        DrawCell(GetMainSpriteList(), &MenuCells, &CellLayouts.info, AlarmDigits[m1], 139, 32);
        DrawCell(GetMainSpriteList(), &MenuCells, &CellLayouts.info, AlarmDigits[m2], 170, 32);
        DrawCell(GetMainSpriteList(), &MenuCells, &CellLayouts.info, AlarmDigits[ah1], 62, 110);
        DrawCell(GetMainSpriteList(), &MenuCells, &CellLayouts.info, AlarmDigits[ah2], 93, 110);
        DrawCell(GetMainSpriteList(), &MenuCells, &CellLayouts.info, 0, 116, 110);
        DrawCell(GetMainSpriteList(), &MenuCells, &CellLayouts.info, AlarmDigits[am1], 139, 110);
        DrawCell(GetMainSpriteList(), &MenuCells, &CellLayouts.info, AlarmDigits[am2], 170, 110);
    }
}

static void ApplyPanelLayers(struct AlarmPanel *panel)
{
    switch (panel->phase) {
    case OPEN_ALARM:
    case ALARM:
    case CLOSE_ALARM:
        MAIN_DISPLAY = (MAIN_DISPLAY & ~0x1f00) | 0x1000;
        break;
    case MENU:
    case CLOSE_MENU:
    case OPEN_MENU:
        MAIN_DISPLAY = (MAIN_DISPLAY & ~0x1f00) | (PanelLayers << 8);
        break;
    }
    if (PanelFadeFrame == 16)
        SetBrightnessBlend(MAIN_BLEND, 31, GetAlarmBrightness());
}

static int IsAlarmPanelVisible(void)
{
    switch (AlarmPanel.phase) {
    case OPEN_ALARM:
    case ALARM:
    case CLOSE_ALARM:
        return 1;
    case MENU:
    case CLOSE_MENU:
    case OPEN_MENU:
        return 0;
    }
    return 0;
}

static int GetAlarmBrightness(void)
{
    switch (AlarmPanel.phase) {
    case MENU: return 0;
    case CLOSE_MENU: return -AlarmPanel.frame;
    case OPEN_ALARM: return AlarmPanel.frame - 16;
    case ALARM: return 0;
    case CLOSE_ALARM: return -AlarmPanel.frame;
    case OPEN_MENU: return AlarmPanel.frame - 16;
    }
    return 0;
}

void InitPanelMessages(void)
{
    int i;
    Panels.visible = 1;
    Panels.mode = 0;
    Panels.step = 0;
    Panels.frame = 0;
    for (i = 0; i < 3; i++) {
        InitMessageBox(ResetMainTextContext(), &Panels.title[i], &TextLayouts.status, 149);
        InitMessageBox(ResetMainTextContext(), &Panels.detail[i], &TextLayouts.status, 127);
    }
}

void DrawPanelStack(void)
{
    struct SpriteList *list;
    int i;

    if (!Panels.visible)
        return;
    Panels.frame += Panels.step;
    if (Panels.step == 1 && Panels.frame == 15)
        Panels.step = 0;
    if (Panels.step == -1 && Panels.frame == 0) {
        Panels.step = 0;
        if (PanelModes[Panels.mode].depth == 1)
            Panels.mode = 0;
        else {
            Panels.frame = 15;
            Panels.mode = PanelModes[Panels.mode].stack[PanelModes[Panels.mode].depth - 2];
        }
    }
    /* Leave one 16-pixel strip of each lower panel visible.
     * 叠放时下层面板各露出 16 像素。 */
    list = GetMainSpriteList();
    for (i = PanelModes[Panels.mode].depth; i > 0; i--) {
        int index = i - 1;
        int behind = PanelModes[Panels.mode].depth - i;
        int base = -behind * 16;
        int y = (short)(base + 64 - Panels.frame * 64 / 15);
        int mode;
        if (behind > 0 && y >= base + 16)
            y = base + 16;
        y -= GetPlayerPanelHeight();
        DrawMessageSprites(&Panels.title[index], 0, (short)y, 0, 1);
        DrawMessageSprites(&Panels.detail[index], 0, (short)y, 0, 1);
        mode = PanelModes[Panels.mode].stack[index];
        if (mode == 17) {
            union Sprite sprite;
            int cell;
            struct ButtonBounds *bounds = GetButtonBounds(&ButtonLayouts.status, 0);
            switch (GetDownloadSignal()) {
            case 0: cell = 19; break;
            case 1: cell = 20; break;
            case 2: cell = 21; break;
            case 3: cell = 22; break;
            }
            DrawCell(GetMainSpriteList(), &MenuCells, &CellLayouts.status, cell, 0, y);
            sprite.words[0] = ((bounds->x.position & 0x1ff) << 16)
                            | (OBJ_32x32 | ((bounds->y.position + y) & 0xff));
            sprite.halves[2] = 0xa3dc;
            AppendSprite(GetMainSpriteList(), &sprite, 0);
        } else {
            int palette = PanelModes[mode].palette;
            if (palette == -1)
                DrawCell(list, &MenuCells, &CellLayouts.status, mode - 1, 0, y);
            else
                DrawCellPalette(list, &MenuCells, &CellLayouts.status, mode - 1, 0, y, palette);
        }
        DrawCell(list, &MenuCells, &CellLayouts.status, 16, 0, y);
    }
}

void RefreshPanelMessages(void)
{
    int i;
    for (i = 0; i < PanelModes[Panels.mode].depth; i++) {
        int mode = PanelModes[Panels.mode].stack[i];
        DrawMessage(&Panels.title[i], &TextLayouts.status, PanelModes[mode].title);
        DrawMessage(&Panels.detail[i], &TextLayouts.status, PanelModes[mode].detail);
    }
}

void ChangePanelMode(int mode)
{
    unsigned depth = PanelModes[mode].depth;
    if (depth >= PanelModes[Panels.mode].depth) {
        int index = depth - 1;
        DrawMessage(&Panels.title[index], &TextLayouts.status, PanelModes[mode].title);
        DrawMessage(&Panels.detail[index], &TextLayouts.status, PanelModes[mode].detail);
        Panels.mode = mode;
        Panels.frame = 0;
        Panels.step = 1;
    } else {
        Panels.frame = 15;
        Panels.step = -1;
    }
}

static void InitPanelGraphics(void)
{
    int theme = USER_SETTINGS->profile.theme;
    u16 (*map)[32];
    int x, y;

    PanelLayers = 31;
    MAIN_DISPLAY = (MAIN_DISPLAY & ~0x1f00) | 0x1f00;
    SetBrightnessBlend(MAIN_BLEND, 31, 16);
    MAIN_BG(0) = (MAIN_BG(0) & 0x43) | 0x10;
    MAIN_BG(1) = (MAIN_BG(1) & 0x43) | 0xd08;
    MAIN_BG(2) = (MAIN_BG(2) & 0x43) | 0xe10;
    MAIN_BG(3) = (MAIN_BG(3) & 0x43) | 0xf10;
    MAIN_BG(0) &= ~3;
    MAIN_BG(1) &= ~3;
    MAIN_BG(2) = (MAIN_BG(2) & ~3) | 3;
    MAIN_BG(3) = (MAIN_BG(3) & ~3) | 3;
    BG0_SCROLL = 0;
    BG1_SCROLL = 0;
    BG2_SCROLL = 0;
    BG3_SCROLL = 0;
    map = (u16 (*)[32])GetMainBg1TilemapBase();
    for (y = 0; y < 24; y++)
        for (x = 0; x < 32; x++)
            map[y][x] = (x + y * 32) | 0x3000;

#if FW_REGION == INTL && FW_INTL_VERSION < 3
    DmaFill32(3, GetMainBg1CharacterBase(), 0, 0x8000);
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    void *tiles = GetMainBg1CharacterBase();
    volatile u32 zero = 0;
    MIi_CpuClear32(zero, tiles, 0x8000);
#endif

    LoadMainBg2Tiles(BgTiles0, 0, (u32)BgTiles1 - (u32)BgTiles0);
    LoadMainBgPalette(Palette0, 0, (u32)Palette1 - (u32)Palette0);
    Backdrop = RGB(0, 0, 0);
    CleanDataCacheRange(&Backdrop, 2);
    LoadMainBgPalette(&Backdrop, 0, 2);
    LoadMainBgPalette(Palette6 + theme * 32, 0x1e0, 32);
    LoadMainBg2Tilemap(BgMap3, 0, (u32)BgMap4 - (u32)BgMap3);
    LoadMainBg3Tilemap(BgMap0, 0, (u32)BgMap1 - (u32)BgMap0);
    InitSpriteList(GetMainSpriteList());
    LoadSpriteResource(GetMainSpriteList(), &MenuCells);
    InitTextContext(ResetMainTextContext(), GetMainSpriteList()->size);
    LoadMainObjPalette(Palette6 + theme * 32, 0x1e0, 32);
}

void ShowDownloadHost(const struct DownloadHost *host)
{
    u16 title[49], description[97];
    if (host) {
        Utf16StrNCpy(title, host->title, 48);
        title[48] = 0;
        Utf16StrNCpy(description, host->description, 96);
        description[96] = 0;
        ChangePanelMode(17);
        DrawMessageText(&Panels.title[1], title);
        DrawMessageText(&Panels.detail[1], description);
        LoadMainObjTiles(host->tiles, 0x1ee00, sizeof(host->tiles));
        LoadMainObjPalette(host->palette, 0x140, sizeof(host->palette));
        OpenPlayerPanel(host);
    } else {
        ClosePlayerPanel();
    }
}

int GetPanelOffset(void)
{
    int depth = PanelModes[Panels.mode].depth;
    if (!depth)
        return 0;
    if (depth >= 2)
        return -16;
    int slide = Panels.frame * 64 / 15 - 48;
    return slide > 0 ? -slide : 0;
}

void InitMenuPanels(void)
{
    PanelsEnabled = 1;
    PanelFadeFrame = 0;
    InitPanelGraphics();
    SetupStatusBar();
    InitCalendar();
    InitClockHands();
    InitPlayerPanel();
    InitAlarmPanel(&AlarmPanel);
    Panels.visible = 0;
}

void StartPanelFade(void)
{
    SetAlphaBlend((volatile u32 *)MAIN_BLEND, 18, 28, 16, 0);
    FadeActive = 1;
}

void UpdatePanelFade(void)
{
    if (FadeActive && (!FadeSecondStage || FadeFrame < 15)) {
        int alpha = ++FadeFrame * 16 / 15;
        MAIN_ALPHA = (16 - alpha) | (alpha << 8);
        if (!FadeSecondStage && FadeFrame == 15) {
            PanelLayers &= ~18;
            MAIN_DISPLAY = (MAIN_DISPLAY & ~0x1f00) | (PanelLayers << 8);
            SetAlphaBlend((volatile u32 *)MAIN_BLEND, 4, 8, 16, 0);
            FadeFrame = 0;
            FadeSecondStage = 1;
        }
    }
    UpdateStatusBar();
    UpdateAnalogClock();
    UpdateCalendarDisplay();
}
