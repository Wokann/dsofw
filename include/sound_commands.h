#ifndef SOUND_COMMANDS_H
#define SOUND_COMMANDS_H

#include "arm7_queue.h"

struct SoundCommandQueue {
    struct MessageQueue queue;
    void *buffer[8];
};

extern struct SoundCommandQueue SoundCommands;

void RegisterSoundCallback(void);
int PostSoundCommand(void);
void InitSoundCommands(void);
void ProcessSoundCommands(void);

#endif
