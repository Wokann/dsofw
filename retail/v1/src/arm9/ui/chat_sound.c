#include "nitro/mi.h"
#include "player_manager.h"
#include "ui_sound.h"

struct StrokeSound {
    struct SoundHandle handle;
    int frames;
    int scale;
    int pitch;
    int target;
};

struct StrokeSound PenSound;
struct ChatEffect ReceivedEffect;

void InitChatSound(void)
{
    volatile unsigned long zero;
    InitChatEffects();
    MI_CpuFill8(&ReceivedEffect, 0, sizeof(ReceivedEffect));
    zero = 0;
    MIi_CpuClearFast(zero, &PenSound, sizeof(PenSound));
    ResetSequenceHandle(&PenSound.handle);
}

void UpdateChatSound(void)
{
    UpdateUiSound();
    UpdateChatEffects();
}

void StartStrokeSound(int sound)
{
    PenSound.frames = 0;
    StartArchiveSequence(&PenSound.handle, 0, sound);
    switch (sound) {
    case SFX_PEN_STROKE: PenSound.scale = 2; break;
    case SFX_ERASER_STROKE: PenSound.scale = 10; break;
    }
}

void StopStrokeSound(void)
{
    StopSequenceByHandle(&PenSound.handle, 0);
}

void UpdateStrokeSound(int distance)
{
    int volume, pitch;
    PenSound.frames++;
    if (distance > 24)
        distance = 24;
    if (distance < 3 && PenSound.frames >= 3)
        volume = 0;
    else
        volume = (distance - 3) * 3 + 64;
    SetPlayerVolume(&PenSound.handle, volume, 0);

    /* Smooth pitch changes after the first sample of each stroke.
     * 每笔从第二次采样起平滑音高变化。 */
    PenSound.target = PenSound.scale * ((distance - 12) * 5);
    pitch = PenSound.target;
    if (PenSound.frames > 1)
        pitch = PenSound.pitch + (pitch - PenSound.pitch) / 2;
    PenSound.pitch = pitch;
    SetTrackPitch(&PenSound.handle, 0xfff, pitch);
}

void PlayReceivedEffect(const struct ChatEffect *effect)
{
    MI_CpuCopy8(effect, &ReceivedEffect, sizeof(ReceivedEffect));
    SelectChatEffect(&ReceivedEffect);
    StartChatEffect();
}
