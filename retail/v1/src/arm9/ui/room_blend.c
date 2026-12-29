#include "types.h"
#include "pictochat.h"
#include "ui_sound.h"
#include "user_settings.h"

#define SUB_DISPLAY (*(volatile u32 *)0x04001000)
#define SUB_BLEND ((volatile u32 *)0x04001050)

enum {
    BG0 = 1, BG1 = 2, BG2 = 4, BG3 = 8, OBJ = 16,
    ROOM_LAYERS = BG0 | BG1 | BG2 | OBJ, BASE_LAYERS = BG0 | BG3,
    HALF = 8, FRAMES = 2 * HALF
};

int RoomBlendFrame;

static unsigned short RoomBlendFadeIn(int frame, int duration);
static unsigned short RoomBlendFadeOut(int frame, int duration);

void SetAlphaBlend(volatile u32 *control, unsigned first, unsigned second, unsigned eva, unsigned evb);

static inline void SetLayers(unsigned layers)
{
    SUB_DISPLAY = (SUB_DISPLAY & ~(31u << 8)) | (layers << 8);
}

unsigned short RoomFadeIn(int frame, int duration)
{
    return frame * 16 / duration;
}

unsigned short RoomFadeOut(int frame, int duration)
{
    return (duration - frame) * 16 / duration;
}

void InitRoomBlend(void)
{
    RoomBlendFrame = 0;
    SetLayers(BASE_LAYERS);
    unsigned evb = RoomBlendFadeOut(RoomBlendFrame, HALF);
    SetAlphaBlend(SUB_BLEND, BG0, BG3,
                  RoomBlendFadeIn(RoomBlendFrame, HALF), evb);
    InitEditorControls();
    ShowLocalJoin();
    UploadRoomGraphics();
    UpdateChatHistory();
}

int FadeToRoom(void)
{
    if (RoomBlendFrame < FRAMES)
        RoomBlendFrame++;
    if (RoomBlendFrame < HALF) {
        SetLayers(BASE_LAYERS);
        unsigned evb = RoomBlendFadeOut(RoomBlendFrame, HALF);
        SetAlphaBlend(SUB_BLEND, BG0, BG3,
                      RoomBlendFadeIn(RoomBlendFrame, HALF), evb);
    } else {
        SetLayers(ROOM_LAYERS);
        unsigned evb = RoomBlendFadeOut(RoomBlendFrame - HALF, HALF);
        SetAlphaBlend(SUB_BLEND, BG1 | BG2 | OBJ, BG0,
                      RoomBlendFadeIn(RoomBlendFrame - HALF, HALF), evb);
    }
    ShowHistoryIcons();
    UpdateChatEditor();
    UpdateChatHistory();
    return RoomBlendFrame == FRAMES;
}

/* Switch layer pairs halfway through the blend. / 混合过半时切换参与显示的图层。 */
int FadeFromRoom(void)
{
    if (RoomBlendFrame < FRAMES)
        RoomBlendFrame++;
    if (RoomBlendFrame < HALF) {
        SetLayers(ROOM_LAYERS);
        unsigned evb = RoomBlendFadeIn(RoomBlendFrame, HALF);
        SetAlphaBlend(SUB_BLEND, BG1 | BG2 | OBJ, BG0,
                      RoomBlendFadeOut(RoomBlendFrame, HALF), evb);
    } else {
        SetLayers(BASE_LAYERS);
        unsigned evb = RoomBlendFadeIn(RoomBlendFrame - HALF, HALF);
        SetAlphaBlend(SUB_BLEND, BG0, BG3,
                      RoomBlendFadeOut(RoomBlendFrame - HALF, HALF), evb);
    }
    HideHistoryIcons();
    UpdateChatEditor();
    UpdateChatHistory();
    return RoomBlendFrame == FRAMES;
}

int TryLeaveRoom(void)
{
    u16 message[128];

    UpdateChatNetwork();
    UpdateChatEditor();
    UpdateChatHistory();
    if (IsEditorExiting()) {
        const unsigned *room = GetRoomSelection();
        FormatRoomExit(message, *room, CopyUserName());
        DrawRoomMessage(message, 0x11);
        FinishRoomExit(1);
        RoomBlendFrame = 0;
        PlayUiSound(SFX_TAP);
        return 1;
    }
    return 0;
}

static unsigned short RoomBlendFadeIn(int frame, int duration)
{
    return frame * 16 / duration;
}

static unsigned short RoomBlendFadeOut(int frame, int duration)
{
    return (duration - frame) * 16 / duration;
}

void UploadRoomGraphics(void)
{
    UploadChatEditor();
    DrawChatHistory();
}
