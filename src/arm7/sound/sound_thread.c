#include "sound_commands.h"
#include "sound_driver.h"
#include "arm7_alarm.h"

enum { SOUND_TICK = 1, SOUND_COMMAND = 2 };

struct SoundWork {
    struct MessageQueue queue;
    void *buffer[8];
    struct TimerAlarm alarm;
    struct Thread thread;
    u8 stack[1024];
};

static struct SoundWork Sound;

void IgnoreSoundDiagnostic(const char *message);
void (*SoundDiagnostic)(const char *message) = IgnoreSoundDiagnostic;

void SoundThreadMain(void *arg);
void PostSoundTick(void *arg);
void InitSoundTimer(void);
void StartSoundTimer(void);
int WaitForSoundMessage(void);

extern char SoundAlarmDiagnosticText[];

static void CreateSoundThread(u32 priority);

void InitSoundService(u32 priority)
{
    InitSoundCommands();
    CreateSoundThread(priority);
}

static void CreateSoundThread(u32 priority)
{
    Arm7CreateThread(&Sound.thread, SoundThreadMain, 0, Sound.stack + sizeof(Sound.stack),
                     sizeof(Sound.stack), priority);
    Arm7WakeThread(&Sound.thread);
}

void InitSoundTimer(void)
{
    Arm7InitMessageQueue(&Sound.queue, Sound.buffer, 8);
    Arm7CreateAlarm(&Sound.alarm);
}

void StartSoundTimer(void)
{
    Arm7SetPeriodicAlarm(&Sound.alarm, Arm7GetTick() + 0x10000, 0xaa8, PostSoundTick, 0);
}

int WaitForSoundMessage(void)
{
    void *message;
    Arm7ReceiveMessage(&Sound.queue, &message, MESSAGE_BLOCK);
    return (int)message;
}

int PostSoundCommand(void)
{
    return Arm7SendMessage(&Sound.queue, (void *)SOUND_COMMAND, 0);
}

void PostSoundTick(void *arg)
{
    if (!Arm7SendMessage(&Sound.queue, (void *)SOUND_TICK, 0))
        SoundDiagnostic(SoundAlarmDiagnosticText);
}

void SoundThreadMain(void *arg)
{
    InitSoundTimer();
    InitChannelState();
    InitSequenceState();
    InitSoundAlarms();
    EnableSoundOutput();
    SetSoundOutput(0, 0, 0, 0);
    SetMasterVolume(127);
    StartSoundTimer();

    /* Only a timer message advances playback. / 只有定时消息会推进播放进度。 */
    for (;;) {
        int tick = 0;
        switch (WaitForSoundMessage()) {
        case SOUND_TICK:
            tick = 1;
            break;
        case SOUND_COMMAND:
            break;
        }
        UpdateChannelRegisters();
        ProcessSoundCommands();
        UpdateSoundSequences(tick);
        UpdateSoundChannels(tick);
        UpdateSoundStatus();
        NextSoundRandom();
    }
}
