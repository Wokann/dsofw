#ifndef SOUND_INSTRUMENT_H
#define SOUND_INSTRUMENT_H

#include "sound_driver.h"

struct InstrumentParams {
    u16 wave, archive;
    unsigned char rootKey;
    unsigned char attack, decay, sustain, release;
    unsigned char pan;
};

struct Instrument {
    unsigned char type;
    struct InstrumentParams params;
};

enum {
    INST_PCM = 1, INST_PULSE, INST_NOISE, INST_DIRECT,
    INST_DRUM = 16, INST_SPLIT
};

int ReadInstrument(const struct SoundBank *bank, int program, int key, struct Instrument *out);
int PlayInstrument(struct SoundChannel *channel, int key, int velocity, int length,
                   const struct SoundBank *bank, const struct Instrument *instrument);

#endif
