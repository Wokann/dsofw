#include "types.h"
#include "button_layouts.h"
#include "font.h"
#include "input.h"
#include "ui_controls.h"
#include "ui_flags.h"
#include "choice_config.h"
#include "dialog.h"
#include "dialog_panel.h"
#include "message_box.h"
#include "cell_layouts.h"
#include "text_layouts.h"

struct Choice {
    int text, nextText, offset, visible, changing;
    struct MessageBox box;
};

static struct ChoiceBar {
    unsigned long flags;
    int offset, input;
    struct TouchButtons controls;
    struct Choice choices[2];
} UiFlags;
static const u16 DialogOffsets[2] = { 0, 96 };

void InitDialogChoices(int first, int second, unsigned long flags)
{
    int i;
    for (i = 0; i < 2; i++) {
        struct Choice *choice = &UiFlags.choices[i];
        choice->nextText = -1;
        choice->changing = 0;
        if (flags & ChoiceMasks[i]) {
            choice->visible = 1;
            choice->offset = 0;
        } else {
            choice->visible = 0;
            choice->offset = 24;
        }
    }
    UiFlags.choices[0].text = first;
    UiFlags.choices[1].text = second;
    UiFlags.flags = flags;
    if (flags & 1)
        UiFlags.offset = 0;
    else
        UiFlags.offset = 24;
    UiFlags.input = 1;
    ResetTouchButtons(&UiFlags.controls);
}

void InitDialogChoiceText(void *context)
{
    int i;
    for (i = 0; i < 2; i++) {
        struct Choice *choice = &UiFlags.choices[i];
        InitMessageBox(context, &choice->box, &TextLayouts.notices, ChoiceConfig[i].message);
        DrawMessage(&choice->box, &TextLayouts.notices, choice->text);
    }
}

#define NOTICE_CELL &MenuCells, &CellLayouts.notices

void DrawDialogChoices(void)
{
    struct SpriteList *sprites = GetSubSpriteList();
    int i;
    for (i = 0; i < 2; i++) {
        struct Choice *choice = &UiFlags.choices[i];
        if (choice->visible && choice->offset != 24) {
            int y = UiFlags.offset + choice->offset;
            int state;
            if (UiFlags.input)
                state = GetButtonPalette(&UiFlags.controls, ChoiceConfig[i].hitbox);
            else
                state = 2;
            DrawMessageSprites(&choice->box, 0, y, 0, 0);
            DrawCellPalette(sprites, NOTICE_CELL, ChoiceConfig[i].cell, 0, y, state);
        }
    }
    DrawCell(sprites, NOTICE_CELL, 0, 0, -UiFlags.offset);
    DrawCell(sprites, NOTICE_CELL, 1, 0, UiFlags.offset);
}

void UpdateDialogChoices(void)
{
    int i;
    if (UiFlags.flags & 1) {
        if (UiFlags.offset != 0)
            UiFlags.offset -= 2;
    } else if (UiFlags.offset != 24) {
        UiFlags.offset += 2;
    }

    for (i = 0; i < 2; i++) {
        struct Choice *choice = &UiFlags.choices[i];
        if (choice->changing) {
            if (choice->offset != 24) {
            #if FW_REGION == INTL && FW_INTL_VERSION < 3
                choice->offset += 2;
            #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
                choice->offset = (int)(choice->offset + 2);
            #endif
            } else {
                if (UiFlags.flags & ChoiceMasks[i])
                    choice->visible = 1;
                else
                    choice->visible = 0;
                if (choice->nextText != -1) {
                    choice->text = choice->nextText;
                    DrawMessage(&choice->box, &TextLayouts.notices, choice->text);
                    choice->nextText = -1;
                }
                choice->changing = 0;
            }
        } else if (choice->offset != 0) {
        #if FW_REGION == INTL && FW_INTL_VERSION < 3
            choice->offset -= 2;
        #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
            choice->offset = (int)(choice->offset - 2);
        #endif
        }
    }
    UpdateTouchButtons(&UiFlags.controls, &ButtonLayouts.notices);
}

void SetDialogChoiceText(int id, int index)
{
    if (UiFlags.choices[index].text != id) {
        UiFlags.choices[index].nextText = id;
        UiFlags.choices[index].changing = 1;
    }
}

int DialogChoiceSelected(int index)
{
    struct Choice *choice = &UiFlags.choices[index];
    unsigned long mask = ChoiceMasks[index];
    int active, touch, key;
    if (UiFlags.input && (UiFlags.flags & mask) && !choice->offset)
        active = 1;
    else
        active = 0;
    touch = CheckButtonRelease(&UiFlags.controls, ChoiceConfig[index].hitbox);
    key = KeysPressed(ChoiceConfig[index].key);
    return active && (touch || key);
}

void SetUiFlag0(void)
{
    UiFlags.flags |= 1;
}

void ClearUiFlag0(void)
{
    UiFlags.flags &= ~1UL;
}

void ShowFirstChoice(void)
{
    if (!(UiFlags.flags & ChoiceMasks[0])) {
        UiFlags.flags |= 2;
        UiFlags.choices[0].changing = 1;
    }
}

void HideFirstChoice(void)
{
    if (UiFlags.flags & ChoiceMasks[0]) {
        UiFlags.flags &= ~2UL;
        UiFlags.choices[0].changing = 1;
    }
}

void ShowSecondChoice(void)
{
    if (!(UiFlags.flags & ChoiceMasks[1])) {
        UiFlags.flags |= 4;
        UiFlags.choices[1].changing = 1;
    }
}

void HideSecondChoice(void)
{
    if (UiFlags.flags & ChoiceMasks[1]) {
        UiFlags.flags &= ~4UL;
        UiFlags.choices[1].changing = 1;
    }
}

#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
int FirstChoiceReady(void)
{
    return (UiFlags.flags & 2) && !UiFlags.choices[0].offset;
}
#endif

int UiTransitionReady(void)
{
    return !(UiFlags.flags & 1) && UiFlags.offset == 24;
}

void EnableChoiceInput(void)
{
    UiFlags.input = 1;
}

void DisableChoiceInput(void)
{
    UiFlags.input = 0;
}

void MoveDialogPanel(void)
{
    int y = DialogOffsets[DialogPanel.target];
    if (DialogPanel.offset < y)
        DialogPanel.offset += 16;
    else if (DialogPanel.offset > y)
        DialogPanel.offset -= 16;
}
