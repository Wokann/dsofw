#include "sound_runtime.h"
#include "ui_sound.h"
#include "sound_archive.h"

static struct SoundHandle UiSound;
static struct SoundArchive ArchiveState;
static u32 StereoBuffer[0x1000 / sizeof(u32)];

void StopStereoEffect(void);
int StartDualBufferProcessor(void *buffer, u32 size, int mode);

void InitUiSound(void)
{
    InitSoundRuntime();
    StartDualBufferProcessor(StereoBuffer, sizeof(StereoBuffer), 1);
    InitMemorySoundArchive(&ArchiveState, &NitroSoundArchive);
    InitArchivePlayers(0);
    ResetSequenceHandle(&UiSound);
}

void UpdateUiSound(void)
{
    ProcessSoundRequests();
}

void PlayUiSound(int id)
{
    StartArchiveSequence(&UiSound, 0, id);
}

void InitSoundHandle(struct SoundHandle *handle)
{
    ResetSequenceHandle(handle);
}

void PlaySoundHandle(int id, struct SoundHandle *handle)
{
    StartArchiveSequence(handle, 0, id);
}

void StopSoundHandle(struct SoundHandle *handle)
{
    StopSequenceByHandle(handle, 0);
}

void StartChatBufferProcessor(void)
{
    StopStereoEffect();
    StartDualBufferProcessor(StereoBuffer, sizeof(StereoBuffer), 1);
}
