#include "arm9/cache.h"
#include "sound_shared.h"

struct SoundStatus *SoundShared;

void CleanAndInvalidateDataCacheRange(const void *addr, u32 size);

u32 ReadPlayerMask(void)
{
    InvalidateDataCacheRange(SoundShared, sizeof(*SoundShared));
    return SoundShared->playerMask;
}

u16 ReadChannelMask(void)
{
    InvalidateDataCacheRange(SoundShared, sizeof(*SoundShared));
    return SoundShared->channelMask;
}

u32 ReadCompletionTag(void)
{
    InvalidateDataCacheRange(SoundShared, sizeof(*SoundShared));
    return SoundShared->completionTag;
}

void InitSoundSharedData(struct SoundStatus *data)
{
    int i, j;

    data->playerMask = 0;
    data->channelMask = 0;
    data->captureMask = 0;
    data->completionTag = 0;

    for (i = 0; i < 16; i++) {
        data->players[i].tick = 0;
        for (j = 0; j < 16; j++)
            data->players[i].variables[j] = -1;
    }
    for (i = 0; i < 16; i++)
        data->globalVariables[i] = -1;
    CleanAndInvalidateDataCacheRange(data, sizeof(*data));
}
