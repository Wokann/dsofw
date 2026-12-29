#ifndef SOUND_SHARED_H
#define SOUND_SHARED_H

#include "types.h"

enum { SOUND_PLAYER_COUNT = 16 };

struct PlayerStatus {
    short variables[16];
    u32 tick;
};

struct SoundStatus {
    u32 completionTag;
    u32 playerMask;
    u16 channelMask;
    u16 captureMask;
    unsigned char reserved[0x14];
    struct PlayerStatus players[SOUND_PLAYER_COUNT];
    short globalVariables[16];
};

extern struct SoundStatus *SoundShared;
void InitSoundSharedData(struct SoundStatus *data);
u32 ReadCompletionTag(void);
u16 ReadChannelMask(void);
u32 ReadPlayerMask(void);

#endif
