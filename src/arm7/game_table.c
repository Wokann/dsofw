#include "game_patch.h"

const struct GamePatch GamePatches[] = {
    { CODE('A','Y','A','J'), 0x00, 0x01, 0, (u32 *)0x022DB8EC, 0 },
    { CODE('A','Y','A','J'), 0x01, 0x01, 0, (u32 *)0x022DB8EC, 0 },
    { CODE('A','T','G','J'), 0x00, 0x01, 0, (u32 *)0x022DBBAC, 0 },
    { CODE('A','D','M','J'), 0xFF, 0x00, 0, (u32 *)0x022DE964, (u32 *)0x022DAEDC },
    { CODE('A','D','M','E'), 0xFF, 0x00, 0, (u32 *)0x022DE964, (u32 *)0x022DAEDC },
    { CODE('A','D','M','P'), 0xFF, 0x00, 0, (u32 *)0x022DE964, (u32 *)0x022DAEDC },
    { CODE('A','S','C','J'), 0x00, 0x00, 0, (u32 *)0x022DB8E8, 0 },
    { CODE('A','S','C','E'), 0x00, 0x00, 0, (u32 *)0x022DB8E8, 0 },
    { CODE('A','S','C','P'), 0x00, 0x00, 0, (u32 *)0x022DB8E8, 0 },
    { CODE('A','B','L','J'), 0x00, 0x01, 0, (u32 *)0x022C39A4, (u32 *)0x022DAE20 },
    { CODE('A','M','9','J'), 0x00, 0x00, 0, (u32 *)0x022C39A4, (u32 *)0x022DAE20 },
};
