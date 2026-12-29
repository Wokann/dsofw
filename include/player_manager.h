#ifndef PLAYER_MANAGER_H
#define PLAYER_MANAGER_H

#include "sound_archive.h"

struct SoundBank;
struct SoundPlayer *AcquireSoundPlayer(struct SoundHandle *handle, int player, int priority);
void ReleaseSoundPlayer(struct SoundPlayer *player);
void StartSoundPlayer(struct SoundPlayer *player, const void *data, u32 offset, struct SoundBank *bank);
void SetSequenceVolume(struct SoundHandle *handle, int volume);
void SetSequenceChannelPriority(struct SoundHandle *handle, int priority);
void SetSequenceOrigin(struct SoundHandle *handle, int archive, int index);
void SetPlayerLimit(int player, int limit);
int CreatePlayerHeap(int player, struct SoundHeap *heap, u32 size);
void SetTrackOption(struct SoundHandle *handle, unsigned mask, int value);
u16 GetPlayerUseCount(unsigned index);
void SetPlayerVolume(struct SoundHandle *handle, int volume, int frames);
void UpdateSoundPlayers(void);
void InitSoundPlayers(void);

#endif
