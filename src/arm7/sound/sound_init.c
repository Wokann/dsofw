#include "sound_commands.h"
#include "sound_state.h"

struct SoundCommandQueue SoundCommands;

void InitSoundCommands(void)
{
    Arm7InitMessageQueue(&SoundCommands.queue, SoundCommands.buffer, 8);
    RegisterSoundCallback();
    Arm7SoundShared = 0;
}
