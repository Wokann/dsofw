#include "types.h"
#include "nitro/mi.h"
#include "chat_sound.h"
#include "lid.h"
#include "pictochat.h"
#include "input.h"
#include "messages.h"
#include "room_wireless.h"
#include "sprite.h"

enum ChatScreen { NO_SCREEN, ROOM_LIST, IN_ROOM };
enum ChatPhase { SWITCH_SCREEN, FADE_IN, ACTIVE, FADE_OUT };

unsigned SelectedRoom;
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    int NextChatScreen, CurrentChatScreen, ChatPhase;
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    int CurrentChatScreen, ChatPhase, NextChatScreen;
#endif

#define MAIN_DISPLAY (*(volatile u32 *)0x04000000)
#define SUB_DISPLAY (*(volatile u32 *)0x04001000)
#define SUB_BG0 (*(volatile u16 *)0x04001008)
#define SUB_BG1 (*(volatile u16 *)0x0400100a)
#define SUB_BG2 (*(volatile u16 *)0x0400100c)
#define SUB_BG3 (*(volatile u16 *)0x0400100e)
#define SUB_SCROLL0 (*(volatile u32 *)0x04001010)

void Arm9SetIrqHandlers(u32 mask, void (*callback)(void));
void Arm9SwiVBlankIntrWait(void);
void SignalVBlank(void);
void InitChatKeys(u16 mask);
void UpdateChatKeys(void);
void InitUiHeap(void);
void ResumeVibration(void);
void PositionChatLayers(void);
void PromptRoomReturn(void);
void UpdateSystemFrame(void);

void PromptAfterChatSleep(void);
void PrepareForChatSleep(void);
void InitPictoChat(void);

void RunPictoChat(void)
{
    int done;

    NextChatScreen = ROOM_LIST;
    CurrentChatScreen = NO_SCREEN;
    ChatPhase = SWITCH_SCREEN;
    Arm9SetIrqHandlers(1, SignalVBlank);
    SetBeforeSleepCallback(PrepareForChatSleep);
    SetAfterSleepCallback(PromptAfterChatSleep);
    InitPictoChat();
    Arm9SwiVBlankIntrWait();

    for (;;) {
        ResetSpriteLists();
        UpdateInputState();
        UpdateChatKeys();

        /* Finish fading out before switching between the list and a room.
         * 当前界面淡出完成后，才在列表与房间之间切换。 */
        if (NextChatScreen && ChatPhase == SWITCH_SCREEN) {
            CurrentChatScreen = NextChatScreen;
            switch (CurrentChatScreen) {
            case ROOM_LIST:
                InitRoomList();
            #if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
                UpdateChatHistory();
            #endif
                break;
            case IN_ROOM: InitRoomBlend(); break;
            }
            NextChatScreen = NO_SCREEN;
            ChatPhase = FADE_IN;
        } else {
            switch (ChatPhase) {
            case FADE_IN:
                switch (CurrentChatScreen) {
                case ROOM_LIST: done = FadeRoomListIn(); break;
                case IN_ROOM: done = FadeToRoom(); break;
                }
                if (done)
                    ChatPhase = ACTIVE;
                break;
            case ACTIVE:
                switch (CurrentChatScreen) {
                case ROOM_LIST: NextChatScreen = UpdateRoomList(); break;
                case IN_ROOM: NextChatScreen = TryLeaveRoom(); break;
                }
                if (NextChatScreen)
                    ChatPhase = FADE_OUT;
                break;
            case FADE_OUT:
                switch (CurrentChatScreen) {
                case ROOM_LIST: done = FadeRoomListOut(); break;
                case IN_ROOM: done = FadeFromRoom(); break;
                }
                if (done)
                    ChatPhase = SWITCH_SCREEN;
                break;
            }
        }

        RefreshFirmwareUiRenderBuffers();
        UploadTextTiles(ResetMainTextContext());
        UploadTextTiles(ResetSubTextContext());
        UpdateSystemFrame();
        UpdateChatSound();
        if (CurrentChatScreen == IN_ROOM)
            UploadRoomGraphics();
        UploadSpriteLists();
    }
}

unsigned *GetRoomSelection(void)
{
    return &SelectedRoom;
}

int IsChatScreenActive(void)
{
    if (ChatPhase == ACTIVE)
        return 1;
    return 0;
}

void InitPictoChat(void)
{
    InitInputState();
    InitChatKeys(0x3f3);
    InitUiHeap();
    ResumeVibration();
    InitChatSound();

    SUB_SCROLL0 = 17 | (25 << 16);
    SUB_BG0 = (SUB_BG0 & 0x43) | 0x4110;
    SUB_BG1 = (SUB_BG1 & 0x43) | 0x0308;
    SUB_BG2 = (SUB_BG2 & 0x43) | 0x0418;
    SUB_BG3 = (SUB_BG3 & 0x43) | 0x0504;
    SUB_BG0 = (SUB_BG0 & ~3) | 3;
    SUB_BG1 = SUB_BG1 & ~3;
    SUB_BG2 = (SUB_BG2 & ~3) | 1;
    SUB_BG3 = (SUB_BG3 & ~3) | 2;
    SUB_DISPLAY = (SUB_DISPLAY & ~0x1f00) | 0x100;

    InitChatHistory();
    InitChatEditor();
    PositionChatLayers();
    DrawRoomMessage(GetMessage(10), 0x13);
    MI_CpuFill8(&SelectedRoom, 0, sizeof(SelectedRoom));
    InitChatNetwork();
}

void PrepareForChatSleep(void)
{
    /* Return to the room list before entering sleep.
     * 进入休眠前先回到房间列表。 */
    MAIN_DISPLAY = MAIN_DISPLAY & ~0x1f00;
    SUB_DISPLAY = SUB_DISPLAY & ~0x1f00;
    InitRoomList();
    HideHistoryIcons();
    NextChatScreen = NO_SCREEN;
    CurrentChatScreen = ROOM_LIST;
    ChatPhase = FADE_IN;
    FinishRoomExit(0);
    WaitForRoomDisconnect();
}

void PromptAfterChatSleep(void)
{
    PromptRoomReturn();
}
