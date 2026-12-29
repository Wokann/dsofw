#ifndef GAME_PATCH_H
#define GAME_PATCH_H

#include "types.h"
#include "boot_shared.h"

#define PATCH_MODE (*(volatile u8 *)0x027ff87a)
#define PATCH_FLAGS (*(volatile u32 *)0x027ff8cc)
#define PATCH_KEY (*(volatile u32 *)0x027ff8d0)

struct GamePatch {
    u32 code;
    u8 revision, flags;
    u16 reserved;
    u32 *target, *extra;
};

#define CODE(a,b,c,d) ((a) | ((b) << 8) | ((c) << 16) | ((d) << 24))

extern const struct GamePatch GamePatches[11];
void ApplyPatternPatch(void);
void ApplyGamePatch(void);
void ApplyKeyedPatch(void);

#endif
