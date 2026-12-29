#include "sound_fade.h"

void InitSoundFade(struct SoundFade *fade)
{
    fade->start = fade->target = 0;
    fade->frame = fade->duration = 0;
}

void SetSoundFade(struct SoundFade *fade, int target, int frames)
{
    fade->start = GetSoundFadeValue(fade);
    fade->target = target;
    fade->duration = frames;
    fade->frame = 0;
}

int GetSoundFadeValue(struct SoundFade *fade)
{
    if (fade->frame >= fade->duration)
        return fade->target;
    return fade->start + fade->frame * (fade->target - fade->start) / fade->duration;
}

void AdvanceSoundFade(struct SoundFade *fade)
{
    if (fade->frame < fade->duration)
        fade->frame++;
}

int SoundFadeFinished(struct SoundFade *fade)
{
    return fade->frame >= fade->duration;
}
