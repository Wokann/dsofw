#include "stereo_capture.h"
#include "sound_runtime.h"
#include "sound_resources.h"
#include "player_manager.h"

static int SoundStarted;

void QueueStopTimers(u32 channels, u32 capture, u32 alarms, u32 flags);
u32 GetRequestTag(void);
int SubmitRequests(int wait);
void WaitForRequest(u32 tag);
struct Request *ReclaimRequests(int wait);
void InitSoundRequests(void);

void InitSoundRuntime(void)
{
    if (!SoundStarted) {
        SoundStarted = 1;
        InitSoundRequests();
        InitSoundReservations();
        InitSoundCapture();
        InitSoundPlayers();
    }
}

void ProcessSoundRequests(void)
{
    while (ReclaimRequests(0))
        ;
    UpdateSoundPlayers();
    UpdateSoundCapture();
    SubmitRequests(0);
}

void SuspendSoundPlayback(void)
{
    u32 tag;

    PauseSoundCapture();
    QueueStopTimers(0, 0, 0, 0);
    tag = GetRequestTag();
    SubmitRequests(1);
    WaitForRequest(tag);
}

void ResumeSoundPlayback(void)
{
    ResumeSoundCapture();
}
