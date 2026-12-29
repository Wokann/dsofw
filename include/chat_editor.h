#ifndef CHAT_EDITOR_H
#define CHAT_EDITOR_H

#include "keyboard.h"
#include "message_box.h"

enum EditorState {
    EDITING, EXITING, OPEN_PROFILE, PROFILE, CLOSE_PROFILE,
    OPEN_NOTICE, NOTICE, CLOSE_NOTICE
};
enum { OK_BUTTON = 17 };

struct ChatEditor {
    int state;
    struct RepeatTimer repeat;
    int pressed;
    const u16 *name, *message;
    int color;
};

extern struct ChatEditor Editor;
extern struct ChatCanvas EditorCanvas;
extern struct MessageBox SenderName, NoticeButton, ProfileButton, KeyPreview;

extern u16 EditorKeyboardMap[32][32];

void LoadSenderPalette(int color);
int GetChatButtonPalette(int button, int selected);
void SelectChatMember(void);
void DrawSenderName(void);
void HandleEditorTouch(struct ChatCanvas *canvas);

#endif
