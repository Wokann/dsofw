#include "button_layouts.h"
#include "dialog.h"
#include "boot_menu.h"

void ResetCardButtons(struct CardButtons *buttons)
{
    ResetTouchButtons(&buttons->touch);
    buttons->choice = -1;
}

void UpdateCardButtons(struct CardButtons *buttons)
{
    UpdateTouchButtons(&buttons->touch, &ButtonLayouts.card);
    if (DialogChoiceSelected(0))
        buttons->choice = 0;
    else if (DialogChoiceSelected(1))
        buttons->choice = 1;
    else
        buttons->choice = -1;
}

int CardButtonReleased(struct CardButtons *buttons, int index)
{
    return CheckButtonRelease(&buttons->touch, index);
}

int CardButtonPressed(struct CardButtons *buttons, int index)
{
    return CheckButtonPress(&buttons->touch, index);
}

int CardButtonState(struct CardButtons *buttons, int index)
{
    return GetButtonState(&buttons->touch, index);
}
