#include "types.h"

u32 SoundRandomState = 0x12345678;

const signed char SoundSineQuarter[33] = {
    0, 6, 12, 19, 25, 31, 37, 43,
    49, 54, 60, 65, 71, 76, 81, 85,
    90, 94, 98, 102, 106, 109, 112, 115,
    117, 120, 122, 123, 125, 126, 126, 127,
    127,
};

unsigned SwiGetVolumeTable(unsigned index);
unsigned short SwiGetPitchTable(unsigned index);

unsigned short GetSoundTimer(int baseTimer, int pitchDelta)
{
    int shift = 0;
    int pitch = -pitchDelta;
    u64 timer;

    /* One octave spans 12 semitones of 64 steps. / 每个八度分成 12 × 64 个音高步进。 */
    while (pitch < 0) {
        shift--;
        pitch += 768;
    }
    while (pitch >= 768) {
        shift++;
        pitch -= 768;
    }

    timer = (u64)SwiGetPitchTable(pitch) + 0x10000;
    timer *= baseTimer;
    /* The BIOS returns the fractional part of a 16.16 ratio. / BIOS 只返回倍率的小数部分。 */
    shift -= 16;
    if (shift <= 0) {
        timer >>= -shift;
    } else if (shift < 32) {
        if ((timer & (~0ULL << (32 - shift))) != 0)
            return 0xffff;
        timer <<= shift;
    } else {
        return 0xffff;
    }

    if (timer < 16)
        timer = 16;
    else if (timer > 0xffff)
        timer = 0xffff;
    return timer;
}

unsigned short GetSoundVolume(int level)
{
    unsigned volume, shift;

    if (level < -723)
        level = -723;
    else if (level > 0)
        level = 0;

    volume = SwiGetVolumeTable(level + 723);
    if (level < -240)
        shift = 3;
    else if (level < -120)
        shift = 2;
    else if (level < -60)
        shift = 1;
    else
        shift = 0;
    return (shift << 8) | volume;
}

signed char GetSoundSine(int phase)
{
    if (phase < 32)
        return SoundSineQuarter[phase];
    if (phase < 64)
        return SoundSineQuarter[64 - phase];
    if (phase < 96)
        return -SoundSineQuarter[phase - 64];
    return -SoundSineQuarter[32 - (phase - 96)];
}

unsigned short NextSoundRandom(void)
{
    SoundRandomState = SoundRandomState * 1664525UL + 1013904223UL;
    return SoundRandomState >> 16;
}
