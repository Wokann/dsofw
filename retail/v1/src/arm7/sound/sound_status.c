#include "sound_driver.h"

struct SoundStatus *Arm7SoundShared;

void SetSoundPlayerVariable(unsigned player, unsigned index, short value)
{
    Arm7SoundShared->players[player].variables[index] = value;
}

void SetSoundGlobalVariable(unsigned index, short value)
{
    Arm7SoundShared->globalVariables[index] = value;
}

void UpdateSoundStatus(void)
{
    u16 channels = 0, captures = 0;
    int i;

    if (!Arm7SoundShared)
        return;

    for (i = 0; i < 16; i++)
        if (IsChannelPlaying(i))
            channels |= 1 << i;
    if (IsCaptureActive(0))
        captures |= 1;
    if (IsCaptureActive(1))
        captures |= 2;

    Arm7SoundShared->channelMask = channels;
    Arm7SoundShared->captureMask = captures;
}
