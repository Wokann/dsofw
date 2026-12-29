#include "sound_instrument.h"
#include "sound_bank.h"

struct DrumKit {
    unsigned char minKey, maxKey;
    struct Instrument instruments[];
};

struct KeySplit {
    unsigned char upperKey[8];
    struct Instrument instruments[];
};

static const struct WaveParams *GetBankWave(const struct SoundBank *bank, int slot, unsigned wave);

int ReadInstrument(const struct SoundBank *bank, int program, int key, struct Instrument *out)
{
    u32 entry;

    if (program < 0)
        return 0;
    if (program >= bank->instrumentCount)
        return 0;
    /* Low byte selects the format, the remaining bits give the bank offset.
     * 低字节标识音色类型，高 24 位是相对音色库起点的偏移。 */
    entry = bank->instruments[program];
    out->type = entry & 0xff;
    switch (out->type) {
    case INST_PCM:
    case INST_PULSE:
    case INST_NOISE:
    case INST_DIRECT:
        out->params =
            *(const struct InstrumentParams *)((const unsigned char *)bank + (entry >> 8));
        break;
    case INST_DRUM: {
        const struct DrumKit *kit =
            (const struct DrumKit *)((const unsigned char *)bank + (entry >> 8));
        int maxKey = kit->maxKey;
        int minKey = kit->minKey;
        if (key < minKey)
            return 0;
        if (key > maxKey)
            return 0;
        *out = kit->instruments[key - minKey];
        break;
    }
    case INST_SPLIT: {
        int i = 0;
        const struct KeySplit *split =
            (const struct KeySplit *)((const unsigned char *)bank + (entry >> 8));
        while (key > split->upperKey[i]) {
            if (++i >= 8)
                return 0;
        }
        *out = split->instruments[i];
        break;
    }
    default:
        return 0;
    }
    return 1;
}

int PlayInstrument(struct SoundChannel *channel, int key, int velocity, int length,
                   const struct SoundBank *bank, const struct Instrument *instrument)
{
    int started;

    switch (instrument->type) {
    case INST_PCM:
    case INST_DIRECT: {
        const struct WaveParams *wave;

        if (instrument->type == INST_PCM)
            wave = GetBankWave(bank, instrument->params.archive, instrument->params.wave);
        else
            wave = (const struct WaveParams *)
                (((u32)instrument->params.archive << 16) | instrument->params.wave);
        if (wave)
            started = StartPcmVoice(channel, wave, wave + 1, length);
        else
            started = 0;
        break;
    }
    case INST_PULSE:
        started = StartPulseVoice(channel, instrument->params.wave, length);
        break;
    case INST_NOISE:
        started = StartNoiseVoice(channel, length);
        break;
    default:
        started = 0;
        break;
    }

    if (!started)
        return 0;
    channel->key = key;
    channel->rootKey = instrument->params.rootKey;
    channel->velocity = velocity;
    SetChannelAttack(channel, instrument->params.attack);
    SetChannelDecay(channel, instrument->params.decay);
    SetChannelSustain(channel, instrument->params.sustain);
    SetChannelRelease(channel, instrument->params.release);
    channel->pan = instrument->params.pan - 64;
    return 1;
}

static const struct WaveParams *GetBankWave(const struct SoundBank *bank, int slot, unsigned wave)
{
    const struct WaveArchive *archive = bank->waves[slot].archive;

    if (!archive)
        return 0;
    if (wave >= archive->waveCount)
        return 0;
    return (const struct WaveParams *)((const unsigned char *)archive + archive->offsets[wave]);
}
