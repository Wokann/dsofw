#include "sound_driver.h"

struct SoundState SoundState;

u16 GetSoundVolume(int level);
u16 GetSoundTimer(int baseTimer, int pitchDelta);

enum { SYNC_START = 1, SYNC_STOP = 2, SYNC_TIMER = 4, SYNC_VOLUME = 8, SYNC_PAN = 16 };

int StepSequence(struct SoundPlayer *player)
{
    int playing = 0;
    int i;

    for (i = 0; i < PLAYER_TRACK_SLOTS; i++) {
        struct SoundTrack *track = GetPlayerTrack(player, i);
        if (track && track->cursor) {
            if (!StepTrack(track, player))
                playing = 1;
            else
                FreePlayerTrack(player, i);
        }
    }
    return !playing;
}

short *GetSequenceVariable(struct SoundPlayer *player, int index)
{
    if (!Arm7SoundShared)
        return 0;
    if (index < 16)
        return &Arm7SoundShared->players[player->id].variables[index];
    return &Arm7SoundShared->globalVariables[index - 16];
}

int AllocateSoundTrack(void)
{
    int i;

    for (i = 0; i < SOUND_TRACK_COUNT; i++) {
        struct SoundTrack *track = &SoundState.tracks[i];
        if (!track->allocated) {
            track->allocated = 1;
            return i;
        }
    }
    return -1;
}

void InitChannelState(void)
{
    int i;

    for (i = 0; i < 16; i++) {
        struct SoundChannel *channel = &SoundState.channels[i];
        channel->id = i;
        channel->sync = 0;
        channel->active = 0;
    }
    StrongChannelLocks = 0;
    WeakChannelLocks = 0;
}

void UpdateChannelRegisters(void)
{
    struct SoundChannel *channel;
    int i;

    for (i = 0; i < 16; i++) {
        channel = &SoundState.channels[i];

        if (!channel->sync)
            continue;
        if (channel->sync & SYNC_STOP)
            StopSoundChannel(i, 0);
        if (channel->sync & SYNC_START) {
            switch (channel->type) {
            case 0:
                ConfigurePcmChannel(i, channel->source.samples, channel->wave.format,
                    channel->wave.loop ? 1 : 2, channel->wave.loopStart, channel->wave.length,
                    channel->volume & 0xff, channel->volume >> 8, channel->timerValue, channel->panValue);
                break;
            case 1:
                ConfigurePulseChannel(i, channel->source.duty, channel->volume & 0xff,
                    channel->volume >> 8, channel->timerValue, channel->panValue);
                break;
            case 2:
                ConfigureNoiseChannel(i, channel->volume & 0xff, channel->volume >> 8,
                    channel->timerValue, channel->panValue);
                break;
            }
        } else {
            if (channel->sync & SYNC_TIMER)
                SetChannelTimer(i, channel->timerValue);
            if (channel->sync & SYNC_VOLUME)
                SetChannelVolume(i, channel->volume & 0xff, channel->volume >> 8);
            if (channel->sync & SYNC_PAN)
                SetChannelPan(i, channel->panValue);
        }
    }

    /* Program all channels before enabling any of them.
     * 先配置所有通道，再统一启用本批需要启动的通道。 */
    for (i = 0; i < 16; i++) {
        channel = &SoundState.channels[i];
        if (channel->sync) {
            if (channel->sync & SYNC_START)
                CHANNEL_ENABLE(i) |= 0x80;
            channel->sync = 0;
        }
    }
}

static inline void EndVoice(struct SoundChannel *channel)
{
    if (channel->callback)
        channel->callback(channel, CHANNEL_FINISHED, channel->callbackArg);
    else
        channel->priority = 0;
    channel->volume = 0;
    channel->active = 0;
}

void UpdateSoundChannels(int tick)
{
    int i;

    for (i = 0; i < 16; i++) {
        int volume = 0;
        int pitch = 0;
        struct SoundChannel *channel;
        int pan = 0;
        int modulation;
        u16 timer;

        channel = &SoundState.channels[i];
        if (!channel->active)
            continue;
        if (channel->starting) {
            channel->sync |= SYNC_START;
            channel->starting = 0;
        } else if (!IsChannelPlaying(i)) {
            EndVoice(channel);
            continue;
        }

        volume += SoundVolumeTable[channel->velocity];
        pitch += (channel->key - channel->rootKey) * 64;
        volume += UpdateEnvelope(channel, tick);
        pitch += UpdateSweepPitch(channel, tick);
        modulation = UpdateModulation(channel, tick);
        switch (channel->modulation.params.type) {
        case 1:
            volume += modulation;
            break;
        case 0:
            pitch += modulation;
            break;
        case 2:
            pan += modulation;
            break;
        }
        volume += channel->volumeOffset;
        pitch += channel->pitchOffset;
        pan += channel->panOffset;
        pan += channel->pan;
        if (channel->envelope == ENVELOPE_RELEASE && volume <= -723) {
            channel->sync = SYNC_STOP;
            EndVoice(channel);
            continue;
        }

        volume = GetSoundVolume(volume);
        timer = GetSoundTimer(channel->wave.timer, pitch);
        if (channel->type == 1)
            timer &= 0xfffc;
        pan += 64;
        if (pan < 0)
            pan = 0;
        else if (pan > 127)
            pan = 127;

        if (volume != channel->volume) {
            channel->volume = volume;
            channel->sync |= SYNC_VOLUME;
        }
        if (timer != channel->timerValue) {
            channel->timerValue = timer;
            channel->sync |= SYNC_TIMER;
        }
        if (pan != channel->panValue) {
            channel->panValue = pan;
            channel->sync |= SYNC_PAN;
        }

        if (tick && channel->length > 0 && --channel->length == 0) {
            if (channel->callback)
                channel->callback(channel, CHANNEL_RELEASED, channel->callbackArg);
            else
                channel->priority = 1;
            ReleaseSoundChannel(channel);
        }
    }
}
