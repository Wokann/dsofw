#include "spi.h"

struct LedSequence {
    u64 bits;
    u16 length;
    u16 frames;
};

enum { SET_LED = 0x66, FIRST_SEQUENCE = 4 };
int LedPattern;
u32 LedFrame;

int CurrentLedMode = 1;
/* Patterns 4–15 play from the most significant bit. / 模式 4 到 15 从最高位开始播放。 */
struct LedSequence LedSequences[] = {
    { 0xaa00000000000000ULL,  8, 1 },
    { 0xcc00000000000000ULL,  8, 1 },
    { 0xe380000000000000ULL, 12, 1 },
    { 0xf0f0000000000000ULL, 16, 1 },
    { 0xf83e000000000000ULL, 20, 1 },
    { 0xfc00000000000000ULL, 12, 1 },
    { 0xff00000000000000ULL, 16, 1 },
    { 0xffc0000000000000ULL, 20, 1 },
    { 0xff00000000000000ULL, 32, 1 },
    { 0xff00ff0000000000ULL, 32, 1 },
    { 0xffffff0000000000ULL, 32, 1 },
    { 0xc300000000000000ULL, 40, 2 }
};

void SetLedPattern(int pattern);

void UpdateLedPattern(void)
{
    int pattern = LedPattern;

    if (pattern == 0) {
        if (QueueSpiTask(POWER_DEVICE, SET_LED, 1, 1))
            SetLedPattern(1);
    } else if (pattern < FIRST_SEQUENCE) {
        if (pattern != CurrentLedMode)
            QueueSpiTask(POWER_DEVICE, SET_LED, 1, pattern);
    } else {
        struct LedSequence *sequence = &LedSequences[pattern - FIRST_SEQUENCE];
        u32 bit = LedFrame / sequence->frames;
        int mode = (sequence->bits & (0x8000000000000000ULL >> bit)) ? 1 : 2;

        if (++LedFrame >= sequence->length * sequence->frames)
            LedFrame = 0;
        if (mode != CurrentLedMode)
            QueueSpiTask(POWER_DEVICE, SET_LED, 1, mode);
    }
}

void SetLedPattern(int pattern)
{
    if (pattern <= 15) {
        LedPattern = pattern;
        LedFrame = 0;
    }
}

int GetLedPattern(void)
{
    return LedPattern;
}
