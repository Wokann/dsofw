#include "types.h"
#include "color.h"
#include "graphics_resources.h"
#include "dialog.h"
#include "graphics_load.h"
#include "input.h"
#include "settings_pages.h"
#include "setup_steps.h"
#include "system_frame.h"
#include "ui_flags.h"

#define MAIN_DISPLAY (*(volatile u32 *)0x04000000)
#define SUB_DISPLAY (*(volatile u32 *)0x04001000)
#define MAIN_BG3 (*(volatile u16 *)0x0400000e)
#define SUB_BG0 (*(volatile u16 *)0x04001008)
#define MAIN_SCROLL (*(volatile u32 *)0x0400001c)
#define SUB_SCROLL (*(volatile u32 *)0x04001010)
#define MAIN_BLEND ((volatile u32 *)0x04000050)
#define SUB_BLEND ((volatile u32 *)0x04001050)
#define MAIN_ALPHA (*(volatile u16 *)0x04000052)
#define SUB_ALPHA (*(volatile u16 *)0x04001052)

void SetAlphaBlend(volatile u32 *control, unsigned first, unsigned second, unsigned eva, unsigned evb);

static const u16 SetupBackdrop = RGB(31, 31, 31);
static int SetupFadeFrame;

void InitSetupNotice(void)
{
    ShowDialog(GetFrameState()->option9 ? 67 : 66, 1);
}

int ShowSetupNotice(void)
{
    return 1;
}

int UpdateSetupNotice(void)
{
    int page = PAGE_NONE;

    if (!DialogActive()) {
        SetStepTransitionTarget(STEP_NAME);
        page = PAGE_NAME;
    } else if (!DialogClosing() && (KeysHeld(0xfff) || TouchPressed())) {
        CloseDialog();
    }
    return page;
}

int HideSetupNotice(void)
{
    return 1;
}

void InitSetupScreen(void)
{
    SetupFadeFrame = 0;
    MAIN_BG3 = (MAIN_BG3 & 0x43) | 0xf00;
    MAIN_BG3 &= ~3;
    MAIN_SCROLL = 0;
    LoadMainBgPalette(Palette0, 0, Palette1 - Palette0);
    LoadMainBgPalette(&SetupBackdrop, 0, 2);
    LoadMainBg3Tiles(BgTiles0, 0, BgTiles1 - BgTiles0);
    LoadMainBg3Tilemap(BgMap0, 0, (unsigned long)BgMap1 - (unsigned long)BgMap0);

    SUB_BG0 = (SUB_BG0 & 0x43) | 0x10;
    SUB_BG0 = (SUB_BG0 & ~3) | 3;
    SUB_SCROLL = 0;
    MAIN_DISPLAY = (MAIN_DISPLAY & ~0x1f00) | 0x800;
    SUB_DISPLAY = (SUB_DISPLAY & ~0x1f00) | 0x1100;
    SetAlphaBlend(MAIN_BLEND, 8, 32, 0, 16);
    SetAlphaBlend(SUB_BLEND, 1, 32, 0, 16);
}

int ShowSetupScreen(void)
{
    int done = 0;

    if (++SetupFadeFrame <= 15) {
        int alpha = SetupFadeFrame * 16 / 15;
        u16 blend = alpha | ((16 - alpha) << 8);
        MAIN_ALPHA = blend;
        SUB_ALPHA = blend;
    } else {
        done = 1;
    }
    return done;
}

int UpdateSetupScreen(void)
{
    int page = PAGE_NONE, mode, step;
    struct FrameState *frame = GetFrameState();

    /* ReadBootOptions only enters this page when option9 or setupNeeded is set.
     * 只有 option9 或 setupNeeded 置位时，启动流程才会进入本页。 */
    if (frame->option9) {
        page = PAGE_CALIBRATION;
        mode = SETUP_CALIBRATION;
        step = STEP_LOST;
    } else if (frame->setupNeeded) {
        if (frame->option13) {
            HideFirstChoice();
            page = PAGE_NOTICE;
            mode = SETUP_NOTICE;
            step = STEP_INTRO;
        } else {
            page = PAGE_LANGUAGE;
            mode = SETUP_LANGUAGE;
            step = STEP_LANGUAGE;
        }
    }
    InitSetupSteps(mode);
    SetStepTransitionTarget(step);
    return page;
}
