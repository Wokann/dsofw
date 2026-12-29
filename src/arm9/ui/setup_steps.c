#include "nitro/mi.h"
#include "arm9/cache.h"
#include "system_frame.h"
#include "color.h"
#include "graphics_resources.h"
#include "cell_layouts.h"
#include "graphics_load.h"
#include "message_box.h"
#include "messages.h"
#include "setup_steps.h"
#include "language_menu.h"
#include "text_layouts.h"
#include "ui_controls.h"
#include "user_settings.h"

#define ARRAY_COUNT(a) (sizeof(a) / sizeof((a)[0]))
#define MAIN_DISPLAY (*(volatile u32 *)0x04000000)
#define MAIN_BG3 (*(volatile u16 *)0x0400000e)
#define MAIN_BLEND ((volatile u32 *)0x04000050)

void SetAlphaBlend(volatile u32 *control, unsigned first, unsigned second, unsigned eva, unsigned evb);
void FormatCurrentDate(u16 *dst);
void FormatCurrentTime(u16 *dst);
void FormatBirthday(u16 *dst);

enum { FADE_IN = 1, DISPLAY_STEP, FADE_OUT };

struct SetupState {
    int phase, current, next, frame;
};

struct SetupStatus {
    struct MessageBox title, description;
    int icon, palette;
    int x, y, targetX, targetY;
};

struct StepInfo {
    signed char y;
    unsigned char x;
    signed char icon;
    unsigned char palette;
    u16 title, description;
};

struct StepPreview {
    unsigned char active, height, rows;
    struct MessageBox label;
};

static struct StepInfo Steps[] = {
    {   0,   0, 4, 6, 139, 117 },
    {   0,  48, 6, 6, 140, 118 },
    {   0,  96, 8, 9, 146, 124 },
    {   0, 144, 9, 9, 147, 125 },
    {   0, 192, 5, 6, 141, 119 },
    { -64, 192, 5, 6, 141, 119 }
};

static struct StepPreview Previews[] = {
    { 0, 0, 5 }, { 0, 0, 4 }, { 0, 0, 3 }, { 0, 0, 2 }, { 0, 0, 1 }
};

static u16 BackgroundColor;
static int StepsVisible;
static struct SetupState Setup;
static struct SetupStatus Status;
static struct MessageBox LostLabels[LANGUAGE_OPTION_COUNT];
static struct MessageBox LanguageLabels[LANGUAGE_OPTION_COUNT];

static void FadeInSteps(void);
static void DrawIntroLabels(void);
static void FadeOutSteps(void);
static void DrawSetupStatus(void);
static void DrawPreviews(void);
static void UpdatePreviews(void);
static void StartPreview(struct StepPreview *preview);
static int PreviewReady(const struct StepPreview *preview);
static struct StepInfo *CurrentStep(void);
static u16 FadeAmount(int frame, int duration);
static u16 FadeRemaining(int frame, int duration);

static inline void RefreshStepText(void)
{
    Status.icon = CurrentStep()->icon;
    Status.palette = CurrentStep()->palette;
    DrawMessageText(&Status.title, GetMessage(CurrentStep()->title));
    DrawMessageText(&Status.description, GetMessage(CurrentStep()->description));
}

static inline int ReadyAt(int i)
{
    return PreviewReady(&Previews[i]);
}

void InitSetupSteps(int mode)
{
    volatile u32 clear = 0;
    struct TextContext *context;
    int i;

    MIi_CpuClearFast(clear, &Setup, sizeof(Setup));
    MAIN_DISPLAY = (MAIN_DISPLAY & ~0x1f00) | 0x1800;
    MAIN_BG3 = (MAIN_BG3 & 0x43) | 0xf00;
    MAIN_BG3 = (MAIN_BG3 & ~3) | 3;
    LoadMainObjPalette(Palette5, 0, Palette6 - Palette5);
    LoadMainBgPalette(Palette0, 0, Palette1 - Palette0);
    BackgroundColor = RGB(31, 31, 31);
    CleanDataCacheRange(&BackgroundColor, 2);
    LoadMainBgPalette(&BackgroundColor, 0, 2);
    LoadMainBg3Tiles(BgTiles0, 0, BgTiles1 - BgTiles0);
    LoadMainBg3Tilemap(BgMap0, 0, (unsigned long)BgMap1 - (unsigned long)BgMap0);
    InitSpriteList(GetMainSpriteList());
    LoadSpriteResource(GetMainSpriteList(), &MenuCells);
    context = ResetMainTextContext();
    InitTextContext(context, GetMainSpriteList()->size);

    for (i = 0; i < ARRAY_COUNT(LostLabels); i++)
        InitLayoutText(ResetMainTextContext(), &LostLabels[i], &TextLayouts.settingsLost, i);
    for (i = 0; i < ARRAY_COUNT(LanguageLabels); i++)
        InitLayoutText(ResetMainTextContext(), &LanguageLabels[i], &TextLayouts.language, i);
    for (i = 0; i < ARRAY_COUNT(Previews); i++)
        InitLayoutText(ResetMainTextContext(), &Previews[i].label, &TextLayouts.preview, i);

    InitMessageBox(ResetMainTextContext(), &Status.title, &TextLayouts.status, 149);
    InitMessageBox(ResetMainTextContext(), &Status.description, &TextLayouts.status, 127);
    DrawMessageText(&Status.title, GetMessage(139));
    DrawMessageText(&Status.description, GetMessage(117));
    Status.x = Status.targetX = Steps[0].x;
    Status.y = Status.targetY = -64;
    Status.icon = Steps[0].icon;
    Status.palette = Steps[0].palette;
    StepsVisible = 1;
    if (mode == SETUP_NOTICE) {
        Setup.current = STEP_INTRO;
        Setup.next = STEP_INTRO;
        Setup.phase = FADE_IN;
        Setup.frame = 0;
    }
}

void StartStepAnimationBefore(int step)
{
    if (Setup.current >= STEP_NAME && step > Setup.current)
        StartPreview(&Previews[Setup.current - STEP_NAME]);
}

void UpdateSetupSteps(void)
{
    if (!StepsVisible)
        return;
    /* Intro pages cross-fade. The remaining steps slide a single status panel.
     * 引导页使用淡入淡出，填写资料时则移动同一个状态面板。 */
    if (Setup.current < STEP_NAME) {
        switch (Setup.phase) {
        case FADE_IN: FadeInSteps(); break;
        case DISPLAY_STEP: DrawIntroLabels(); break;
        case FADE_OUT: FadeOutSteps(); break;
        }
    } else {
        switch (Setup.phase) {
        case FADE_IN:
        case FADE_OUT:
            if (Setup.next)
                Setup.current = Setup.next;
            Setup.next = 0;
            Setup.phase = DISPLAY_STEP;
            Setup.frame = 0;
            Status.targetX = Steps[Setup.current - STEP_NAME].x;
            Status.targetY = Steps[Setup.current - STEP_NAME].y;
            /* fall through */
        case DISPLAY_STEP:
            DrawSetupStatus();
            break;
        }
    }
}

void SetStepTransitionTarget(int step)
{
    if (Setup.next != step) {
        Setup.next = step;
        Setup.phase = FADE_OUT;
        Setup.frame = 0;
    }
}

static void FadeInSteps(void)
{
    Setup.frame++;
    u16 bg = FadeRemaining(Setup.frame, 8);
    SetAlphaBlend(MAIN_BLEND, 16, 8, FadeAmount(Setup.frame, 8), bg);
    DrawIntroLabels();
    if (Setup.frame >= 8)
        Setup.phase = DISPLAY_STEP;
}

static void DrawIntroLabels(void)
{
    int i;

    if (Setup.current == STEP_LOST) {
        for (i = 0; i < ARRAY_COUNT(LostLabels); i++)
            DrawMessageSprites(&LostLabels[i], 0, 0, 0, 0);
    } else if (Setup.current == STEP_LANGUAGE) {
        for (i = 0; i < ARRAY_COUNT(LanguageLabels); i++)
            DrawMessageSprites(&LanguageLabels[i], 0, 0, 0, 0);
    }
}

static void FadeOutSteps(void)
{
    Setup.frame++;
    if (Setup.current == STEP_INTRO) {
        u16 bg = FadeRemaining(Setup.frame, 8);
        SetAlphaBlend(MAIN_BLEND, 16, 8, FadeAmount(Setup.frame, 8), bg);
        DrawFixedCell(GetMainSpriteList(), &MenuCells, &CellLayouts.setup, 0);
        DrawFixedCell(GetMainSpriteList(), &MenuCells, &CellLayouts.setup, 1);
        DrawFixedCell(GetMainSpriteList(), &MenuCells, &CellLayouts.setup, 2);
        DrawFixedCell(GetMainSpriteList(), &MenuCells, &CellLayouts.setup, 3);
        DrawFixedCell(GetMainSpriteList(), &MenuCells, &CellLayouts.setup, 4);
        DrawFixedCell(GetMainSpriteList(), &MenuCells, &CellLayouts.setup, 5);
        DrawFixedCell(GetMainSpriteList(), &MenuCells, &CellLayouts.setup, 6);
        DrawFixedCell(GetMainSpriteList(), &MenuCells, &CellLayouts.setup, 7);
        DrawFixedCell(GetMainSpriteList(), &MenuCells, &CellLayouts.setup, 8);
    } else {
        u16 bg = FadeAmount(Setup.frame, 8);
        SetAlphaBlend(MAIN_BLEND, 16, 8, FadeRemaining(Setup.frame, 8), bg);
    }
    DrawIntroLabels();
    if (Setup.frame >= 8) {
        if (Setup.current == STEP_INTRO) {
            DrawMessageText(&Status.title, GetMessage(139));
            DrawMessageText(&Status.description, GetMessage(117));
        }
        Setup.phase = FADE_IN;
        Setup.frame = 0;
        Setup.current = Setup.next;
        Setup.next = 0;
    }
}

static void DrawSetupStatus(void)
{
    *(volatile u16 *)MAIN_BLEND = 0;
    UpdatePreviews();
    if (Status.x > Status.targetX) {
        Status.x -= 4;
        if (Status.x == Status.targetX)
            RefreshStepText();
    } else if (Status.x < Status.targetX) {
        Status.x += 4;
        if (Status.x == Status.targetX)
            RefreshStepText();
    }
    if (Status.y > Status.targetY)
        Status.y -= 4;
    else if (Status.y < Status.targetY)
        Status.y += 4;

    DrawMessageSprites(&Status.title, 0, -Status.y, 0, 0);
    DrawMessageSprites(&Status.description, 0, -Status.y, 0, 0);
    DrawFixedCellPalette(GetMainSpriteList(), &MenuCells, &CellLayouts.setup, 0, Status.x <= 32 ? 2 : 4);
    DrawFixedCellPalette(GetMainSpriteList(), &MenuCells, &CellLayouts.setup, 1, Status.x <= 80 ? 2 : 4);
    DrawFixedCellPalette(GetMainSpriteList(), &MenuCells, &CellLayouts.setup, 2, Status.x <= 128 ? 2 : 4);
    DrawFixedCellPalette(GetMainSpriteList(), &MenuCells, &CellLayouts.setup, 3, Status.x <= 176 ? 2 : 4);
    DrawFixedCellPalette(GetMainSpriteList(), &MenuCells, &CellLayouts.setup, 4, Setup.current != STEP_DONE ? 2 : 4);
    if (Status.x <= 32)
        DrawFixedCell(GetMainSpriteList(), &MenuCells, &CellLayouts.setup, 5);
    if (Status.x <= 80)
        DrawFixedCell(GetMainSpriteList(), &MenuCells, &CellLayouts.setup, 6);
    if (Status.x <= 128)
        DrawFixedCell(GetMainSpriteList(), &MenuCells, &CellLayouts.setup, 7);
    if (Status.x <= 176)
        DrawFixedCell(GetMainSpriteList(), &MenuCells, &CellLayouts.setup, 8);

    DrawCell(GetMainSpriteList(), &MenuCells, &CellLayouts.setup, 10, Status.x, -Status.y);
    DrawCellPalette(GetMainSpriteList(), &MenuCells, &CellLayouts.status, Status.icon, 0, -Status.y, Status.palette);
    DrawCell(GetMainSpriteList(), &MenuCells, &CellLayouts.status, 16, 0, -Status.y);
    DrawPreviews();
}

static void DrawPreviews(void)
{
    int i;
    int row;

    for (i = 0; i < ARRAY_COUNT(Previews); i++) {
        for (row = 0; row < Previews[i].rows; row++) {
            int bottom = (row + 1) * 16;
            int height = Previews[i].height;
            if (height > bottom)
                DrawCell(GetMainSpriteList(), &MenuCells, &CellLayouts.setup, 9, i * 48, -bottom);
            else
                DrawCell(GetMainSpriteList(), &MenuCells, &CellLayouts.setup, 9, i * 48, -(height & ~2));
        }
        if (PreviewReady(&Previews[i]) || Setup.current == STEP_DONE)
            DrawMessageSprites(&Previews[i].label, 0, 0, 0, 0);
    }
}

static void UpdatePreviews(void)
{
    int i;
    u16 text[10];

    /* Each confirmed value appears once its column has risen to full height.
     * 每一列升到指定高度后，才显示该项已确认的内容。 */
    for (i = 0; i < ARRAY_COUNT(Previews); i++) {
        if (Previews[i].active && !PreviewReady(&Previews[i])) {
        #if FW_REGION == INTL && FW_INTL_VERSION < 3
            Previews[i].height += 4;
        #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
            struct StepPreview *preview = &Previews[i];
            preview->height = preview->height + 4;
        #endif
        }
        if (PreviewReady(&Previews[i])) {
            switch (i + STEP_NAME) {
            case STEP_NAME:
            #if FW_REGION == INTL
                DrawMessageText(&Previews[i].label, CopyUserName());
            #elif FW_REGION == IQUE || FW_REGION == KOR
                if (GetFrameState()->namePreviewDrawn)
                    break;
                DrawMessageText(&Previews[i].label, CopyUserName());
                GetFrameState()->namePreviewDrawn = 1;
            #endif

                break;
            case STEP_DATE:
                FormatCurrentDate(text);
                DrawMessageText(&Previews[i].label, text);
                break;
            case STEP_TIME:
                FormatCurrentTime(text);
                DrawMessageText(&Previews[i].label, text);
                break;
            case STEP_BIRTHDAY:
                FormatBirthday(text);
                DrawMessageText(&Previews[i].label, text);
                break;
            }
        }
    }
}

static void StartPreview(struct StepPreview *preview)
{
    if (preview->height == 0)
        preview->active = 1;
}

static int PreviewReady(const struct StepPreview *preview)
{
    return preview->height >= preview->rows * 16;
}

static struct StepInfo *CurrentStep(void)
{
    return &Steps[Setup.current - STEP_NAME];
}

static u16 FadeAmount(int frame, int duration)
{
    return frame * 16 / duration;
}

static u16 FadeRemaining(int frame, int duration)
{
    return (duration - frame) * 16 / duration;
}
