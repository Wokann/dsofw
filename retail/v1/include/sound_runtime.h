#ifndef SOUND_RUNTIME_H
#define SOUND_RUNTIME_H

void InitSoundRuntime(void);
void ProcessSoundRequests(void);
void SuspendSoundPlayback(void);
void ResumeSoundPlayback(void);

#endif
