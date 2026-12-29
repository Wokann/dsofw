#include "sound_driver.h"

u32 WeakChannelLocks;
u32 StrongChannelLocks;

const unsigned char VolumeShifts[4] = {
    0, 1, 2, 4,
};

const unsigned char ChannelOrder[16] = {
    4, 5, 6, 7, 2, 0, 3, 1, 8, 9, 10, 11, 14, 12, 15, 13,
};

const unsigned char AttackRates[19] = {
    0, 1, 5, 14, 26, 38, 51, 63,
    73, 84, 92, 100, 109, 116, 123, 127,
    132, 137, 143,
};

int CompareChannelVolume(struct SoundChannel *a, struct SoundChannel *b);
u16 EnvelopeRate(int value);
void BeginVoice(struct SoundChannel *channel, int length);
void InitVoice(struct SoundChannel *channel, SoundChannelCallback callback, void *arg, int priority);
void ResetModulation(struct ChannelModulation *mod);
signed char GetSoundSine(int phase);

int StartPcmVoice(struct SoundChannel *channel, const struct WaveParams *wave,
                  const void *data, int length)
{
    channel->type = 0;
    channel->wave = *wave;
    channel->source.samples = data;
    BeginVoice(channel, length);
    return 1;
}

int StartPulseVoice(struct SoundChannel *channel, unsigned duty, int length)
{
    if (channel->id < 8)
        return 0;
    if (channel->id > 13)
        return 0;
    channel->type = 1;
    channel->source.duty = duty;
    channel->wave.timer = 0x1f46;
    BeginVoice(channel, length);
    return 1;
}

int StartNoiseVoice(struct SoundChannel *channel, int length)
{
    if (channel->id < 14)
        return 0;
    if (channel->id > 15)
        return 0;
    channel->type = 2;
    channel->wave.timer = 0x1f46;
    BeginVoice(channel, length);
    return 1;
}

void SetChannelAttack(struct SoundChannel *channel, int attack)
{
    if (attack < 109)
        channel->attack = 255 - attack;
    else
        channel->attack = AttackRates[127 - attack];
}

void SetChannelDecay(struct SoundChannel *channel, int decay)
{
    channel->decay = EnvelopeRate(decay);
}

void SetChannelSustain(struct SoundChannel *channel, int sustain)
{
    channel->sustain = sustain;
}

void SetChannelRelease(struct SoundChannel *channel, unsigned char release)
{
    channel->release = EnvelopeRate(release);
}

void ReleaseSoundChannel(struct SoundChannel *channel)
{
    channel->envelope = ENVELOPE_RELEASE;
}

int IsSoundChannelActive(struct SoundChannel *channel)
{
    return channel->active;
}

struct SoundChannel *AllocateSoundChannel(u32 channels, int priority, int ignoreWeakLocks,
                                          SoundChannelCallback callback, void *arg)
{
    struct SoundChannel *best;
    int i;

    /* Explicit track masks may override weak reservations only.
     * 音轨明确指定通道时，只允许越过弱锁。 */
    channels &= ~StrongChannelLocks;
    if (!ignoreWeakLocks)
        channels &= ~WeakChannelLocks;
    best = 0;
    for (i = 0; i < 16; i++) {
        unsigned id = ChannelOrder[i];
        if (channels & (1 << id)) {
            struct SoundChannel *channel = &SoundState.channels[id];
            if (!best) {
                best = channel;
                continue;
            }
            if (channel->priority > best->priority)
                continue;
            if (channel->priority == best->priority && CompareChannelVolume(best, channel) >= 0)
                continue;
            best = channel;
        }
    }

    if (!best)
        return 0;
    if (priority < best->priority)
        return 0;
    /* Detach the previous owner before reusing the channel.
     * 复用通道前先通知原音轨摘链。 */
    if (best->callback)
        best->callback(best, CHANNEL_TAKEN, best->callbackArg);
    best->sync = 2;
    best->active = 0;
    InitVoice(best, callback, arg, priority);
    return best;
}

void ClearChannelCallback(struct SoundChannel *channel)
{
    if (channel) {
        channel->callback = 0;
        channel->callbackArg = 0;
    }
}

static inline void StopVoices(u32 channels)
{
    struct SoundChannel *channel;
    int i;

    for (i = 0; i < 16 && channels; i++, channels >>= 1) {
        if (channels & 1) {
            channel = &SoundState.channels[i];
            if (StrongChannelLocks & (1 << i))
                continue;
            if (channel->callback)
                channel->callback(channel, CHANNEL_TAKEN, channel->callbackArg);
            StopSoundChannel(i, 0);
            channel->priority = 0;
            ClearChannelCallback(channel);
            channel->sync = 0;
            channel->active = 0;
        }
    }
}

void StopUnlockedChannels(u32 channels, u32 flags)
{
    StopVoices(channels);
}

void LockSoundChannels(u32 channels, u32 flags)
{
    StopVoices(channels);
    if (flags & 1)
        WeakChannelLocks |= channels;
    else
        StrongChannelLocks |= channels;
}

void UnlockSoundChannels(u32 channels, u32 flags)
{
    if (flags & 1)
        WeakChannelLocks &= ~channels;
    else
        StrongChannelLocks &= ~channels;
}

void InvalidateWaveData(u32 start, u32 end)
{
    unsigned char i;

    for (i = 0; i < 16; i++) {
        struct SoundChannel *channel = &SoundState.channels[i];
        if (channel->type == 0 && start <= (u32)channel->source.samples &&
            (u32)channel->source.samples <= end) {
            channel->starting = 0;
            StopSoundChannel(i, 0);
        }
    }
}

void InitSoundModulation(struct SoundModulation *mod)
{
    mod->type = 0;
    mod->depth = 0;
    mod->range = 1;
    mod->speed = 16;
    mod->delay = 0;
}

void ResetModulation(struct ChannelModulation *mod)
{
    mod->phase = 0;
    mod->counter = 0;
}

void StepModulation(struct ChannelModulation *mod)
{
    unsigned index;

    if (mod->counter < mod->params.delay) {
        mod->counter++;
    } else {
        unsigned phase = mod->phase;
        unsigned step = mod->params.speed << 6;
        phase += step;
        index = phase >> 8;

        while (index >= 128)
            index -= 128;
        mod->phase += step;
        mod->phase &= 0xff;
        mod->phase |= index << 8;
    }
}

int GetModulation(struct ChannelModulation *mod)
{
    if (!mod->params.depth)
        return 0;
    unsigned index;

    if (mod->counter < mod->params.delay)
        return 0;
    return GetSoundSine((unsigned)mod->phase >> 8) * mod->params.depth * mod->params.range;
}

void InitVoice(struct SoundChannel *channel, SoundChannelCallback callback, void *arg, int priority)
{
    channel->next = 0;
    channel->callback = callback;
    channel->callbackArg = arg;
    channel->length = 0;
    channel->priority = priority;
    channel->volume = 127;
    channel->starting = 0;
    channel->key = 60;
    channel->rootKey = 60;
    channel->velocity = 127;
    channel->pan = 0;
    channel->volumeOffset = 0;
    channel->pitchOffset = 0;
    channel->panOffset = 0;
    channel->sweepPitch = 0;
    channel->sweepLength = 0;
    channel->sweepCounter = 0;
    channel->attack = 127;
    channel->decay = 127;
    channel->sustain = 127;
    channel->release = 127;
    InitSoundModulation(&channel->modulation.params);
}

void BeginVoice(struct SoundChannel *channel, int length)
{
    channel->envelopeLevel = -723 * 128;
    channel->envelope = ENVELOPE_ATTACK;
    channel->length = length;
    ResetModulation(&channel->modulation);
    channel->starting = 1;
    channel->active = 1;
}

u16 EnvelopeRate(int value)
{
    if (value == 127)
        return 0xffff;
    if (value == 126)
        return 0x3c00;
    if (value < 50)
        return value * 2 + 1;
    return 0x1e00 / (126 - value);
}

int CompareChannelVolume(struct SoundChannel *a, struct SoundChannel *b)
{
    int left = a->volume & 0xff;
    int right = b->volume & 0xff;

    left <<= 4;
    right <<= 4;
    left >>= VolumeShifts[a->volume >> 8];
    right >>= VolumeShifts[b->volume >> 8];
    if (left != right)
        return left < right ? 1 : -1;
    return 0;
}

int UpdateEnvelope(struct SoundChannel *channel, int tick)
{
    if (tick) {
        switch (channel->envelope) {
        case ENVELOPE_ATTACK:
            channel->envelopeLevel = -((-channel->envelopeLevel * channel->attack) >> 8);
            if (channel->envelopeLevel == 0)
                channel->envelope = ENVELOPE_DECAY;
            break;
        case ENVELOPE_DECAY: {
            int sustain = SoundVolumeTable[channel->sustain] * 128;
            channel->envelopeLevel -= channel->decay;
            if (channel->envelopeLevel <= sustain) {
                channel->envelopeLevel = sustain;
                channel->envelope = ENVELOPE_SUSTAIN;
            }
            break;
        }
        case ENVELOPE_SUSTAIN:
            break;
        case ENVELOPE_RELEASE:
            channel->envelopeLevel -= channel->release;
            break;
        }
    }
    return channel->envelopeLevel >> 7;
}
