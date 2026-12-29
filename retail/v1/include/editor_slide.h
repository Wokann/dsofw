#ifndef EDITOR_SLIDE_H
#define EDITOR_SLIDE_H

#include "fixed_math.h"
#include "input.h"

struct EditorSlide {
    fx32 offset;
    int gap;
};

int SlideEditorOut(struct EditorSlide *slide, int *frame);
int CloseEditorGap(struct EditorSlide *slide);
int SlideEditorIn(struct EditorSlide *slide, int *frame);
void InitEditorSlide(struct EditorSlide *slide);
int EditorButtonPalette(struct TouchButtons *buttons, int index, unsigned short key);
int EditorButtonRepeats(struct TouchButtons *buttons, int index, unsigned short key);

#endif
