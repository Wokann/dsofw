#ifndef PICTOCHAT_H
#define PICTOCHAT_H

unsigned *GetRoomSelection(void);
int IsChatScreenActive(void);
void UploadRoomGraphics(void);

void InitRoomList(void);
int FadeRoomListIn(void);
int UpdateRoomList(void);
int FadeRoomListOut(void);

void InitRoomBlend(void);
int FadeToRoom(void);
int TryLeaveRoom(void);
int FadeFromRoom(void);
void InitChatNetwork(void);
void UpdateChatNetwork(void);
void FinishRoomExit(int leaving);
void FormatRoomExit(unsigned short *message, unsigned room, const unsigned short *name);
void FormatRoomNotice(unsigned short *text, unsigned room);

void DrawRoomMessage(const unsigned short *message, int type);
void InitChatHistory(void);
void DrawChatHistory(void);
void UpdateChatHistory(void);
void ShowHistoryIcons(void);
void HideHistoryIcons(void);

void InitChatEditor(void);
void InitEditorControls(void);
int IsEditorExiting(void);
void ShowLocalJoin(void);
int GetChatExitAction(void);
int CanSendChatMessage(void);
void QueueChatMessage(const unsigned char *pixels, unsigned size);
void UpdateChatEditor(void);
void UploadChatEditor(void);

enum {
    KEY_A = 1, KEY_B = 2, KEY_SELECT = 4, KEY_START = 8,
    KEY_RIGHT = 0x10, KEY_LEFT = 0x20, KEY_UP = 0x40, KEY_DOWN = 0x80, KEY_R = 0x100, KEY_L = 0x200, KEY_X = 0x400, KEY_Y = 0x800
};
enum { RELEASED, L_FIRST, R_FIRST, L_REPEAT, R_REPEAT };

unsigned short GetChatKeys(void);
void RepeatNextChatMessage(void);
void NextChatMessage(void);
void RepeatPreviousChatMessage(void);
void PreviousChatMessage(void);

int ScrollChatMessage(int direction, int snap);
int CopyHistoryMessage(unsigned char *dst);
void AppendHistoryMessage(const unsigned char *pixels, unsigned size, int palette, const unsigned short *name);
void JumpToLatestMessage(void);

#endif
