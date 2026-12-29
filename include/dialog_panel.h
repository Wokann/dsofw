#ifndef DIALOG_PANEL_H
#define DIALOG_PANEL_H

#include "input.h"
#include "message_box.h"

struct DialogPanel {
    int y, textY, frameY, offset;
    int frames, message, style, phase, target, closing;
    struct TouchButtons buttons;
    struct MessageBox body, noLabel, yesLabel;
};

extern struct DialogPanel DialogPanel;
void MoveDialogPanel(void);

#endif
