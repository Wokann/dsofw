#ifndef SOUND_BANK_H
#define SOUND_BANK_H

#include "types.h"

struct WaveLink {
    struct WaveArchive *archive;
    struct WaveLink *next;
};

struct WaveArchive {
    unsigned char header[0x18];
    struct WaveLink *links;
    u32 reserved[7];
    u32 waveCount;
    u32 offsets[];
};

struct SoundBank {
    unsigned char header[0x18];
    struct WaveLink waves[4];
    u32 instrumentCount;
    u32 instruments[];
};

#endif
