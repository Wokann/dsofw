#ifndef SYSTEM_FRAME_H
#define SYSTEM_FRAME_H

struct FrameState {
    union {
        unsigned long flags;
        struct {
            unsigned long setupNeeded : 1;
            unsigned long option13 : 1;
            unsigned long option9 : 1;
            unsigned long startHeld : 1;
            unsigned long bootSlot2 : 1;
            unsigned long autoSlot1 : 1;
            unsigned long forceSlot1 : 1;
            unsigned long : 1;
            unsigned long allowShortcut : 1;
            unsigned long backlightEnabled : 1;
            unsigned long backlightOn : 1;
        #if FW_REGION == IQUE || FW_REGION == KOR
            unsigned long namePreviewDrawn : 1;
        #endif
        };
    };
    unsigned long frame;
};

struct FrameState *GetFrameState(void);
void StopVibration(void);

#endif
