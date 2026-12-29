#include "sound_commands.h"
#include "sound_request.h"
#include "sound_driver.h"

void ProcessSoundCommands(void)
{
    void *message;

    /* One completion per list, even when an opcode is unknown.
     * 每条链表只计一次完成，未知命令会被跳过。 */
    while (Arm7ReceiveMessage(&SoundCommands.queue, &message, 0)) {
        struct Request *record = message;
        while (record) {
            struct Request req = *record;

            switch (req.command) {
            case SND_START_SEQUENCE:
                StartSequence(req.args[0], (const unsigned char *)req.args[1],
                              req.args[2], (const struct SoundBank *)req.args[3]);
                break;
            case SND_STOP_SEQUENCE:
                StopSequence(req.args[0]);
                break;
            case SND_PAUSE_SEQUENCE:
                PauseSequence(req.args[0], req.args[1]);
                break;
            case SND_SET_PLAYER_PARAMETER:
                SetPlayerParameter(req.args[0], req.args[1], req.args[2], req.args[3]);
                break;
            case SND_SET_TRACK_PARAMETER:
                SetTrackParameter(req.args[0] & 0xffffff, req.args[1], req.args[2], req.args[3],
                    (req.args[0] >> 24) & 0xff);
                break;
            case SND_SET_TRACK_MUTE:
                SetTrackMute(req.args[0], req.args[1], req.args[2]);
                break;
            case SND_SET_TRACK_CHANNEL_MASK:
                SetTrackChannelMask(req.args[0], req.args[1], req.args[2]);
                break;
            case SND_SET_PLAYER_VARIABLE:
                SetSoundPlayerVariable(req.args[0], req.args[1], (short)req.args[2]);
                break;
            case SND_SET_GLOBAL_VARIABLE:
                SetSoundGlobalVariable(req.args[0], (short)req.args[1]);
                break;
            case SND_START_TIMERS:
                StartSoundTimers(req.args[0], req.args[1], req.args[2], req.args[3]);
                break;
            case SND_STOP_TIMERS:
                StopSoundTimers(req.args[0], req.args[1], req.args[2], req.args[3]);
                break;
            case SND_CONFIGURE_CAPTURE:
                ConfigureSoundCapture((req.args[2] >> 31) & 1, (req.args[2] >> 30) & 1,
                    (void *)req.args[0], req.args[1], (req.args[2] >> 29) & 1,
                    (req.args[2] >> 28) & 1, (req.args[2] >> 27) & 1);
                break;
            case SND_CONFIGURE_ALARM:
                ConfigureSoundAlarm(req.args[0], req.args[1], req.args[2], req.args[3]);
                break;
            case SND_SET_CHANNEL_TIMERS:
                SetChannelTimers(req.args[0], req.args[1]);
                break;
            case SND_SET_CHANNEL_VOLUMES:
                SetChannelVolumes(req.args[0], req.args[1], req.args[2]);
                break;
            case SND_SET_CHANNEL_PANS:
                SetChannelPans(req.args[0], req.args[1]);
                break;
            case SND_CONFIGURE_PCM_CHANNEL:
                ConfigurePcmChannel(req.args[0] & 0xffff, (void *)(req.args[1] & 0x7ffffff),
                    (req.args[3] >> 24) & 3, (req.args[3] >> 26) & 3, req.args[3] & 0xffff,
                    req.args[2] & 0x3fffff, (req.args[2] >> 24) & 0x7f, (req.args[2] >> 22) & 3,
                    (req.args[0] >> 16) & 0xffff, (req.args[3] >> 16) & 0x7f);
                break;
            case SND_CONFIGURE_PULSE_CHANNEL:
                ConfigurePulseChannel(req.args[0], req.args[3], req.args[1] & 0x7f,
                    (req.args[1] >> 8) & 3, (req.args[2] >> 8) & 0xffff, req.args[2] & 0x7f);
                break;
            case SND_CONFIGURE_NOISE_CHANNEL:
                ConfigureNoiseChannel(req.args[0], req.args[1] & 0x7f, (req.args[1] >> 8) & 3,
                    (req.args[2] >> 8) & 0xffff, req.args[2] & 0x7f);
                break;
            case SND_SET_PAN_ATTENUATION:
                SetPanAttenuation(req.args[0]);
                break;
            case SND_SET_MASTER_VOLUME:
                SetMasterVolume(req.args[0]);
                break;
            case SND_SET_OUTPUT:
                SetSoundOutput(req.args[0], req.args[1], req.args[2], req.args[3]);
                break;
            case SND_LOCK_CHANNELS:
                LockSoundChannels(req.args[0], req.args[1]);
                break;
            case SND_UNLOCK_CHANNELS:
                UnlockSoundChannels(req.args[0], req.args[1]);
                break;
            case SND_STOP_UNLOCKED_CHANNELS:
                StopUnlockedChannels(req.args[0], req.args[1]);
                break;
            case SND_INVALIDATE_SEQUENCE_DATA:
                InvalidateSequenceData(req.args[0], req.args[1]);
                break;
            case SND_INVALIDATE_BANK_DATA:
                InvalidateBankData(req.args[0], req.args[1]);
                break;
            case SND_INVALIDATE_WAVE_DATA:
                InvalidateWaveData(req.args[0], req.args[1]);
                break;
            case SND_SET_SHARED:
                Arm7SoundShared = (struct SoundStatus *)req.args[0];
                break;
            case SND_READ_STATE:
                CopySoundState(&SoundState, (void *)req.args[0], sizeof(SoundState));
                break;
            }
            record = req.next;
        }
        Arm7SoundShared->completionTag++;
    }
}
