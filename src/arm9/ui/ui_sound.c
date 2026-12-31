#include "sound_runtime.h"
#include "ui_sound.h"
#include "sound_archive.h"

#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    /* P1 now owns the idle-channel check. / V3 起由 P1 检查空闲声道。 */
    static u32 ProcessorState;
#endif
static struct SoundHandle UiSound;
#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    u32 SoundIdleFrames;
#endif
static struct SoundArchive ArchiveState;
#ifdef EXTEND_VERSION
/* Keep capture invalidation out of neighboring buffers. / 音频缓存失效不能影响相邻缓冲区。 */
__attribute__((aligned(32)))
#endif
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
#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    if (!ProcessorState)
        ProcessorState = 1;
#endif
}

#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
void StopChatBufferProcessor(void)
{
    ProcessorState = 2;
    StopStereoEffect();
}

void UpdateChatBufferProcessor(void)
{
    if (ProcessorState == 1)
        CheckIdleChannels();
}
#endif
