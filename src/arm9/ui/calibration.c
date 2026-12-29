#include "nitro/mi.h"
#include "boot_shared.h"
#include "ui_sound.h"
#include "button_layouts.h"
#include "cell_layouts.h"
#include "dialog.h"
#include "input.h"
#include "message_box.h"
#include "messages.h"
#include "setup_steps.h"
#include "system_frame.h"
#include "text_layouts.h"
#include "touch.h"
#include "ui_controls.h"
#include "ui_flags.h"
#include "user_settings.h"

#define SUB_DISPLAY (*(volatile u32 *)0x04001000)
#define SUB_BLEND ((volatile u32 *)0x04001050)
#define SUB_ALPHA (*(volatile u16 *)0x04001052)

void SetAlphaBlend(volatile u32 *control, unsigned first, unsigned second, unsigned eva, unsigned evb);
void SetSetupDialogDrawing(int enabled);
void SaveUserSettings(struct UserSettings *settings);
void Arm9SwiCpuSet(const void *src, void *dst, u32 mode);

enum { MOVE, SAMPLE, ADVANCE, SHOW_TEST, TEST, RETRY, FINISH };
enum { FADE_IN, VISIBLE, FADE_OUT };
enum { ACCEPT, CANCEL, REPEAT };

struct Point {
    short x, y;
};

struct Reading {
    u16 x, y;
};

struct RetryButton {
    int visible;
    struct MessageBox label;
    struct TouchButtons buttons;
    short y;
};

static const struct Point Targets[] = {
    { 32, 32 }, { 224, 160 }, { 128, 96 }
};
static const struct Point TestOrigins[] = {
    { -48, 48 }, { 240, -16 }, { 304, 144 }, { 16, 208 }
};

static struct {
    /* Only the first two samples are saved. The center sample temporarily
     * occupies the low half of phase until the next step is selected.
     * 仅保存前两组读数。中心点的纵坐标暂用阶段号低半字，随后由新阶段覆盖。 */
    union {
        struct {
            short x, y, spread;
            struct Reading previous;
            struct Reading readings[3];
        };
        struct {
            u16 beforePhase[10];
            int phase;
        };
    };
    int stable, sampleDelay, fade, point;
    struct RetryButton retry;
    int testing;
    int hit[4];
    struct Reading test[4];
    int fadeMode;
    struct MessageBox testLabel, sampleLabel;
} Cal;

static void ResetCalibration(void)
{
    volatile u32 clear = 0;
    MIi_CpuClearFast(clear, &Cal, sizeof(Cal));
    Cal.x = -16;
    Cal.y = 208;
}

static void SaveCalibration(void)
{
    struct TouchReference ref[2];
    ref[0].x = Cal.readings[0].x;
    ref[0].y = Cal.readings[0].y;
    ref[0].pixelX = Targets[0].x;
    ref[0].pixelY = Targets[0].y;
    ref[1].x = Cal.readings[1].x;
    ref[1].y = Cal.readings[1].y;
    ref[1].pixelX = Targets[1].x;
    ref[1].pixelY = Targets[1].y;
    BOOT_SHARED->settingsInvalid = 0;
    Arm9SwiCpuSet(ref, USER_SETTINGS->touch, sizeof(ref) / sizeof(u16));
    SaveUserSettings(USER_SETTINGS);
}

static void RestoreCalibration(void)
{
    struct TouchCalibration cal;
    const struct TouchReference *ref = USER_SETTINGS->touch;
    ComputeTouchCalibration(&cal,
        ref[0].x, ref[0].y,
        ref[0].pixelX, ref[0].pixelY,
        ref[1].x, ref[1].y,
        ref[1].pixelX, ref[1].pixelY);
    SetTouchCalibration(&cal);
    EnableTouchInput();
}

static void UpdateCalibrationFade(void)
{
    if (Cal.fade < 15) {
        int alpha = ++Cal.fade * 16 / 15;
        if (Cal.fadeMode == FADE_OUT)
            alpha = 16 - alpha;
        SUB_ALPHA = alpha | ((16 - alpha) << 8);
    } else if (Cal.fadeMode == FADE_OUT) {
        Cal.fade = 0;
        Cal.fadeMode = FADE_IN;
        Cal.testing = !Cal.testing;
    } else if (Cal.fadeMode == FADE_IN) {
        Cal.fadeMode = VISIBLE;
    }
}

static void SwitchCalibrationLabel(void)
{
    Cal.fade = 0;
    Cal.fadeMode = FADE_OUT;
}

#if FW_REGION == INTL && FW_INTL_VERSION < 3
    #define RETRY_HIDDEN_Y (-24)
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    #define RETRY_HIDDEN_Y (-48)
#endif

static void SlideRetryButton(struct RetryButton *button)
{
    switch (button->visible) {
    case 1:
        if (button->y < 0)
#if FW_REGION == INTL && FW_INTL_VERSION < 3
            button->y += 2;
        break;
    case 0:
        if (button->y > RETRY_HIDDEN_Y)
            button->y -= 2;
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
            button->y = button->y + 2;
        break;
    case 0:
        if (button->y > RETRY_HIDDEN_Y)
            button->y = button->y - 2;
#endif
        break;
    }
}

static int ReadStablePoint(struct Reading *out)
{
    struct TouchSample raw;
    int done = 0;
    do {
        RequestTouchSample();
    } while (GetTouchSample(&raw));

    /* Require five stable samples and average the last two.
     * 连续五次读数稳定后，取最后两次的平均值。 */
    if (!raw.pressed || raw.invalid) {
        Cal.stable = 0;
    } else if (!Cal.stable ||
               Cal.previous.x - raw.x < -50 || Cal.previous.x - raw.x > 50 ||
               Cal.previous.y - raw.y < -50 || Cal.previous.y - raw.y > 50) {
        Cal.stable = 1;
        Cal.previous.x = raw.x;
        Cal.previous.y = raw.y;
    } else if (Cal.stable == 4) {
        out->x = (Cal.previous.x + raw.x) / 2;
        out->y = (Cal.previous.y + raw.y) / 2;
        Cal.stable = 0;
        done = 1;
    } else {
        Cal.previous.x = raw.x;
        Cal.previous.y = raw.y;
        Cal.stable++;
    }
    return done;
}

static void MoveTarget(void)
{
    struct TouchSample raw;
    struct TouchCalibration cal;
    do {
        RequestTouchSample();
    } while (GetTouchSample(&raw));

    if (Cal.y < Targets[Cal.point].y)
        Cal.y += 8;
    else if (Cal.y > Targets[Cal.point].y)
        Cal.y -= 8;
    else if (Cal.x < Targets[Cal.point].x)
        Cal.x += 8;
    else if (Cal.x > Targets[Cal.point].x)
        Cal.x -= 8;
    else if (!raw.pressed) {
        Cal.sampleDelay = 0;
        Cal.phase = SAMPLE;
        if (Cal.point == 2) {
            ComputeTouchCalibration(&cal,
                Cal.readings[0].x, Cal.readings[0].y, Targets[0].x, Targets[0].y,
                Cal.readings[1].x, Cal.readings[1].y, Targets[1].x, Targets[1].y);
            SetTouchCalibration(&cal);
            EnableTouchInput();
        }
    }
}

static int SampleTarget(int *choice)
{
    int next = 0;
    /* Use two points for calibration, then check the center within four pixels.
     * 先用两点校准，再检查中心点两轴的误差是否都在四个像素以内。 */
    if (Cal.point < 2) {
        if (ReadStablePoint(&Cal.readings[Cal.point])) {
            PlayUiSound(SFX_TAP);
            Cal.phase = ADVANCE;
            Cal.point++;
        }
    } else if (Cal.point == 2) {
        if (ReadStablePoint(&Cal.readings[Cal.point])) {
            if (GetTouchX() < Targets[2].x - 4 || GetTouchX() > Targets[2].x + 4 ||
                GetTouchY() < Targets[2].y - 4 || GetTouchY() > Targets[2].y + 4) {
                Cal.point = 0;
                PlayUiSound(SFX_TAP);
            } else {
                Cal.point++;
                PlayUiSound(SFX_SELECT);
            }
            Cal.phase = ADVANCE;
        }
    }
    if (!GetFrameState()->option9 && *choice == CANCEL) {
        PlayUiSound(SFX_CANCEL);
        RestoreCalibration();
        next = 1;
    }
    return next;
}

static int AdvanceCalibration(void)
{
    if (Cal.point >= 3) {
        if (GetFrameState()->option9) {
            SaveCalibration();
            Cal.phase = FINISH;
        } else {
            SwitchCalibrationLabel();
            Cal.phase = SHOW_TEST;
        }
    } else {
        Cal.phase = MOVE;
    }
    return 0;
}

static int FinishCalibration(void)
{
    if (!DialogActive())
        return GetFrameState()->option9 ? 4 : 1;
    return 0;
}

static void RevealTestTargets(void)
{
    if (Cal.y < 208)
        Cal.y += 8;
    else if (Cal.y > 208)
        Cal.y -= 8;
    else if (Cal.x < -16)
        Cal.x += 8;
    else if (Cal.x > -16)
        Cal.x -= 8;
    else if (Cal.spread < 64)
        Cal.spread += 8;
    else {
        EnableChoiceInput();
        ShowFirstChoice();
        ShowSecondChoice();
        SetDialogChoiceText(31, 0);
        SetDialogChoiceText(39, 1);
        Cal.retry.visible = 1;
        Cal.phase = TEST;
    }
}

static int HandleTestChoice(int *choice)
{
    int next = 0;
    if (*choice == ACCEPT) {
        PlayUiSound(SFX_CONFIRM);
        SaveCalibration();
        ShowDialog(89, 0);
        Cal.phase = FINISH;
        HideFirstChoice();
        HideSecondChoice();
        Cal.retry.visible = 0;
    } else if (*choice == CANCEL) {
        PlayUiSound(SFX_CANCEL);
        RestoreCalibration();
        next = 1;
    #if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
        HideFirstChoice();
        HideSecondChoice();
        Cal.retry.visible = 0;
    #endif
    }
    if (*choice == REPEAT) {
        PlayUiSound(SFX_SELECT);
        Cal.point = 0;
        Cal.phase = RETRY;
        ResetInputState();
        DisableTouchInput();
        DisableChoiceInput();
        HideFirstChoice();
        HideSecondChoice();
        Cal.retry.visible = 0;
    }
    return next;
}

static void HideTestTargets(void)
{
    if (Cal.spread > 0)
        Cal.spread -= 8;
    else {
        SwitchCalibrationLabel();
        HideFirstChoice();
        Cal.retry.visible = 0;
        Cal.phase = MOVE;
    }
}

static void DrawCalibration(void)
{
    int palette, i;
    GetSubSpriteList();
    palette = GetButtonPalette(&Cal.retry.buttons, 0);
    DrawMessageSprites(&Cal.retry.label, 0, Cal.retry.y, 0, 0);
    DrawCellPalette(GetSubSpriteList(), &MenuCells, &CellLayouts.calibration,
                    1, 0, Cal.retry.y, palette);
    DrawDialogChoices();
    DrawDialogPanel();
    DrawCell(GetSubSpriteList(), &MenuCells, &CellLayouts.calibration, 0, Cal.x, Cal.y);
    DrawCell(GetSubSpriteList(), &MenuCells, &CellLayouts.calibration, 3, 0, Cal.y);
    DrawCell(GetSubSpriteList(), &MenuCells, &CellLayouts.calibration, 4, Cal.x, 0);
    if (!GetFrameState()->option9) {
        if (Cal.testing) {
            for (i = 0; i < 4; i++) {
                if (Cal.hit[i])
                    DrawCell(GetSubSpriteList(), &MenuCells, &CellLayouts.calibration,
                             6, Cal.test[i].x, Cal.test[i].y);
                DrawCell(GetSubSpriteList(), &MenuCells, &CellLayouts.calibration,
                         0, Cal.test[i].x, Cal.test[i].y);
            }
            DrawMessageSprites(&Cal.testLabel, 0, 0, 0, 1);
            DrawFixedCellMode(GetSubSpriteList(), &MenuCells, &CellLayouts.calibration, 2, 1);
        } else {
            DrawMessageSprites(&Cal.sampleLabel, 0, 0, 0, 1);
            DrawFixedCellMode(GetSubSpriteList(), &MenuCells, &CellLayouts.calibration, 5, 1);
        }
    }
}

void InitCalibration(void)
{
    ResetCalibration();
    SUB_DISPLAY = (SUB_DISPLAY & ~0x1f00) | 0x1100;
    SetAlphaBlend(SUB_BLEND, 0, 1, 0, 16);
    SetSetupDialogDrawing(0);
    HideFirstChoice();
    HideSecondChoice();
    ResetTouchButtons(&Cal.retry.buttons);
    Cal.retry.y = RETRY_HIDDEN_Y;
    Cal.retry.visible = 0;
    ResetInputState();
    DisableTouchInput();
    DisableChoiceInput();
    InitMessageBox(ResetSubTextContext(), &Cal.retry.label, &TextLayouts.calibration, 2);
    InitMessageBox(ResetSubTextContext(), &Cal.testLabel, &TextLayouts.calibration, 0);
    InitMessageBox(ResetSubTextContext(), &Cal.sampleLabel, &TextLayouts.calibration, 1);
}

int FadeInCalibration(void)
{
    DrawCalibration();
    return 1;
}

int UpdateCalibration(void)
{
    int next = 0;
    int button = -1;
    int choice, i;

    UpdateCalibrationFade();
    UpdateTouchButtons(&Cal.retry.buttons, &ButtonLayouts.calibration);
    if (DialogChoiceSelected(0))
        choice = ACCEPT;
    else if (DialogChoiceSelected(1) || KeysPressed(2))
        choice = CANCEL;
    else if (Cal.retry.visible == 1 && Cal.retry.y == 0 &&
             (CheckButtonRelease(&Cal.retry.buttons, 0) || KeysPressed(0x400)))
        choice = REPEAT;
    else
        choice = -1;

    for (i = 0; i < 4; i++)
        Cal.hit[i] = 0;
    if (TouchPressed()) {
        int x = GetTouchX();
        int y = GetTouchY();
        button = HitTestButtons(&ButtonLayouts.calibration, x, y);
    }
    if (button == 1)
        Cal.hit[0] = 1;
    else if (button == 2)
        Cal.hit[1] = 1;
    else if (button == 4)
        Cal.hit[2] = 1;
    else if (button == 3)
        Cal.hit[3] = 1;

    Cal.test[0].x = TestOrigins[0].x + Cal.spread;
    Cal.test[0].y = TestOrigins[0].y;
    Cal.test[1].x = TestOrigins[1].x;
    Cal.test[1].y = TestOrigins[1].y + Cal.spread;
    Cal.test[2].x = TestOrigins[2].x - Cal.spread;
    Cal.test[2].y = TestOrigins[2].y;
    Cal.test[3].x = TestOrigins[3].x;
    Cal.test[3].y = TestOrigins[3].y - Cal.spread;

    switch (Cal.phase) {
    case MOVE: MoveTarget(); break;
    case SAMPLE: next = SampleTarget(&choice); break;
    case ADVANCE: next = AdvanceCalibration(); break;
    case SHOW_TEST: RevealTestTargets(); break;
    case TEST: next = HandleTestChoice(&choice); break;
    case RETRY: HideTestTargets(); break;
    case FINISH: next = FinishCalibration(); break;
    }
    SlideRetryButton(&Cal.retry);
    DrawCalibration();
    if (next) {
        Cal.fade = 0;
        if (GetFrameState()->allowShortcut)
            SetStepTransitionTarget(STEP_LANGUAGE);
        DisableChoiceInput();
    }
    return next;
}

int FadeOutCalibration(void)
{
    int done = 0;
    if (Cal.fade < 15) {
        int alpha = ++Cal.fade * 16 / 15;
        SUB_ALPHA = (16 - alpha) | (alpha << 8);
    }
    if (Cal.spread > 0)
        Cal.spread -= 8;
    else if (Cal.y < 208)
        Cal.y += 8;
    else if (Cal.y > 208)
        Cal.y -= 8;
    else if (Cal.x < -16)
        Cal.x += 8;
    else if (Cal.x > -16)
        Cal.x -= 8;
    else {
        SetSetupDialogDrawing(1);
        EnableTouchInput();
        EnableChoiceInput();
        done = 1;
    }
#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    SlideRetryButton(&Cal.retry);
#endif
    DrawCalibration();
    return done;
}
