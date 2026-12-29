#ifndef SOUND_FADE_H
#define SOUND_FADE_H

struct SoundFade {
    int start, target, frame, duration;
};

int SoundFadeFinished(struct SoundFade *fade);
void AdvanceSoundFade(struct SoundFade *fade);
int GetSoundFadeValue(struct SoundFade *fade);
void SetSoundFade(struct SoundFade *fade, int target, int frames);
void InitSoundFade(struct SoundFade *fade);

#endif
