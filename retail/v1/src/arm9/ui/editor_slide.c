#include "editor_slide.h"

#define SUB_ALPHA (*(volatile unsigned short *)0x04001052)

int EditorButtonRepeats(struct TouchButtons *buttons, int index, unsigned short key)
{
    if (CheckKeyRepeat(key) || CheckButtonRepeat(buttons, index))
        return 1;
    return 0;
}

int EditorButtonPalette(struct TouchButtons *buttons, int index, unsigned short key)
{
    int palette = 2;

    if (KeysHeld(key))
        palette = 3;
    switch (GetButtonState(buttons, index)) {
    case BUTTON_DOWN:
    case BUTTON_HELD:
        palette = 3;
        break;
    case BUTTON_OUTSIDE:
        palette = 15;
        break;
    }
    return palette;
}

void InitEditorSlide(struct EditorSlide *slide)
{
    slide->gap = 32;
    slide->offset = 32 << 12;
}

int SlideEditorIn(struct EditorSlide *slide, int *frame)
{
    int done = 0;
    int tick = *frame;

    /* Both the 15-frame fade and the fixed-point slide must finish.
     * 等待 15 帧淡入和定点位移都结束。 */
    if (++tick <= 15 || slide->offset > 500) {
        if (tick <= 15) {
            int a = tick * 16 / 15;
            SUB_ALPHA = a | ((16 - a) << 8);
        }
        slide->offset = (slide->offset * 2500) >> 12;
    } else {
        slide->offset = 0;
        done = 1;
    }
    *frame = tick;
    return done;
}

int CloseEditorGap(struct EditorSlide *slide)
{
    int done = 0;

    if (slide->gap)
    #if FW_REGION == INTL && FW_INTL_VERSION < 3
        slide->gap -= 4;
    #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
        slide->gap = (unsigned)slide->gap - 4;
    #endif
    else
        done = 1;
    return done;
}

int SlideEditorOut(struct EditorSlide *slide, int *frame)
{
    int done = 0;
    int tick = *frame;

    if (tick < 15) {
        int a = ++tick * 16 / 15;
        SUB_ALPHA = (16 - a) | (a << 8);
        slide->offset += 4 << 12;
    } else {
        done = 1;
    }
    *frame = tick;
    return done;
}
