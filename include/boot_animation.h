#ifndef BOOT_ANIMATION_H
#define BOOT_ANIMATION_H

#include "fixed_math.h"

struct BootKey {
    unsigned char frame, curve;
    short x, y;
    unsigned char palette, scale;
};

struct BootPair {
    unsigned short count;
    struct BootKey keys[2];
};

struct BootTriple {
    unsigned short count;
    struct BootKey keys[3];
};

struct BootSequence {
    struct BootPair logo[12];
    struct BootTriple effects[8];
};

extern const struct BootSequence BootSequence;

#ifdef EXTEND_8_LANGUAGES
extern const struct BootSequence IQueBootSequence;
const void *GetBootLogoCells(void);
#else
#define GetBootLogoCells() (&DownloadCells)
#endif

enum { POS_X, POS_Y, PALETTE, SCALE, CHANNELS };

struct Keyframe {
    unsigned frame;
    fx32 value[CHANNELS];
    fx32 curve;
};

struct BootTrack {
    struct Keyframe keys[4];
    fx32 value[CHANNELS];
    unsigned count;
};

struct BootAnimation {
    int frame;
    int fadeFrame;
    int fading;
    struct BootTrack tracks[20];
};

void FadeBootAnimation(struct BootAnimation *anim);
void UpdateBootAnimation(struct BootAnimation *anim);
void InitBootAnimation(struct BootAnimation *anim);
void DrawBootAnimation(struct BootAnimation *anim, int showCard);

#endif
