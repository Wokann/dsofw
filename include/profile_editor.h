#ifndef PROFILE_EDITOR_H
#define PROFILE_EDITOR_H

#include "nitro/mi.h"
#include "boot_shared.h"
#include "ui_sound.h"
#include "button_layouts.h"
#include "cell_layouts.h"
#include "dialog.h"
#include "graphics_load.h"
#include "input.h"
#include "keyboard.h"
#include "message_box.h"
#include "messages.h"
#include "pictochat.h"
#include "profile_input.h"
#include "setup_steps.h"
#include "system_frame.h"
#include "text_layouts.h"
#include "ui_controls.h"
#include "ui_flags.h"
#include "user_settings.h"

void InitChatKeys(u16 mask);
void UpdateChatKeys(void);
void LoadKeyboardPalette(void);
void SetAlphaBlend(volatile u32 *control, unsigned first, unsigned second, unsigned eva, unsigned evb);
void *ZeroBytes(void *dst, unsigned size);
void SaveUserSettings(struct UserSettings *settings);
void ShowDialog(int id, int style);
void RefreshUserName(void);

#define SUB_DISPLAY (*(volatile u32 *)0x04001000)
#define SUB_BG0_CTRL (*(volatile u16 *)0x04001008)
#define SUB_BG3_CTRL (*(volatile u16 *)0x0400100E)
#define SUB_BG0_SCROLL (*(volatile u32 *)0x04001010)
#define SUB_BG3_SCROLL (*(volatile u32 *)0x0400101C)
#define SUB_BLEND ((volatile u32 *)0x04001050)
#define KEYBOARD_SCROLL(y) ((((u32)(y) << 16) & 0x01ff0000) | (-40 & 0x1ff))

enum { FRAMES = 16, BG0 = 1, BG3 = 8, OBJ = 16, SAVE = 5, CANCEL = 6 };

/* Only handle dialog backspace when no repeated hardware key is pending.
 * 有实体按键连发时，不再处理对话框的退格操作。 */
static inline void ReadProfileKeyboard(void)
{
    UpdateChatKeys();
    if (DialogChoiceSelected(0) || (GetChatKeys() & KEY_A)) {
        PressKeyboardCursor();
    } else if (DialogChoiceSelected(1) && !GetChatKeys()) {
        if (GetProfileInputLength() > 0)
            PlayUiSound(SFX_BACKSPACE_DOWN);
        BackspaceProfile();
    }
    if (KeysPressed(KEY_Y))
        CycleKeyboardPage();
    else if (GetChatKeys() & KEY_X)
        CycleProfileKana();
    UpdateKeyboardInput();
    ApplyProfileKey();
}

static inline void SelectProfilePage(struct TouchButtons *buttons)
{
    if (CheckButtonRelease(buttons, 0))
        SetChatKeyboardPage(0);
    else if (CheckButtonRelease(buttons, 1))
        SetChatKeyboardPage(1);
    else if (CheckButtonRelease(buttons, 2))
        SetChatKeyboardPage(2);
    else if (CheckButtonRelease(buttons, 3))
        SetChatKeyboardPage(3);
    else if (CheckButtonRelease(buttons, 4))
        SetChatKeyboardPage(4);
}

static inline void ShowProfileLayers(unsigned layers)
{
    SUB_DISPLAY = (SUB_DISPLAY & ~(31u << 8)) | (layers << 8);
}

static inline void InitKeyboardLayers(u16 (*map)[32])
{
    SUB_BG0_SCROLL = 0;
    SUB_BG0_CTRL = (SUB_BG0_CTRL & 0x43) | 0x10;
    SUB_BG3_CTRL = (SUB_BG3_CTRL & 0x43) | 0xA18;
    ShowProfileLayers(BG0 | OBJ);
    LoadSubBg3Tilemap(map, 0, 0x800);
}

#endif
