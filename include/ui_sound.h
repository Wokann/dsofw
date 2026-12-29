#ifndef UI_SOUND_H
#define UI_SOUND_H

#include "chat_sound.h"

enum UiSoundId {
#define EFFECT(id, seq, volume, channel, priority, player) id,
#include "effects.inc"
#undef EFFECT
    SFX_COUNT
};

void InitSoundHandle(struct SoundHandle *handle);
void PlaySoundHandle(int id, struct SoundHandle *handle);
void StopSoundHandle(struct SoundHandle *handle);
void PlayUiSound(int id);
void UpdateUiSound(void);
void InitUiSound(void);
void StartChatBufferProcessor(void);
void CheckIdleChannels(void);

#endif
