#include "boot_transfer.h"
#include "game_patch.h"

#define GAME_CODE (*(u32 *)0x027ffe0c)
#define REVISION (*(u8 *)0x027ffe1e)

struct KeyedPatch {
    u32 code, key;
    u32 *target;
};

extern const u32 ExtraInstructions[], PatchInstructions[];
extern const struct KeyedPatch KeyedPatches[1];

void ApplyGamePatch(void)
{
    int found = 0;
    int count = sizeof(GamePatches) / sizeof(GamePatches[0]);
    const struct GamePatch *p = GamePatches;

    for (; count-- > 0; ++p) {
        u32 flags;
        if (GAME_CODE != p->code)
            continue;
        flags = PATCH_FLAGS;
        if (flags && !((u8)flags & p->flags))
            continue;
        if (p->revision == 0xff) {
            if (REVISION < 8) {
                found = 1;
                break;
            }
        } else if (p->revision == REVISION) {
            found = 1;
            break;
        }
    }
    if (found) {
        u32 *extra = p->extra;
        if (extra) {
            extra[0] = ExtraInstructions[0];
            extra[1] = ExtraInstructions[1];
        }
        Arm7SwiCpuFastSet(PatchInstructions, p->target, 5);
    }
}

void ApplyKeyedPatch(void)
{
    int count = sizeof(KeyedPatches) / sizeof(KeyedPatches[0]);
    const struct KeyedPatch *p = KeyedPatches;

    if (!PATCH_FLAGS)
        return;
    for (; count-- > 0; ++p) {
        if (PATCH_KEY == p->key && GAME_CODE == p->code) {
            Arm7SwiCpuFastSet(PatchInstructions, p->target, 5);
            PATCH_FLAGS = 0;
            break;
        }
    }
    PATCH_KEY = 0;
}

const struct KeyedPatch KeyedPatches[] = {
    { CODE('N','T','R','J'), 0x51, (u32 *)0x022db8e8 }
};
