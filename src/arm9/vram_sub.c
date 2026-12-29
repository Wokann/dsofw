#include "vram_banks.h"

void SetSubBgBanks(int mask)
{
    VramBanks[GROUP_LCDC] = ~mask & (VramBanks[GROUP_LCDC] | VramBanks[GROUP_SUB_BG]);
    VramBanks[GROUP_SUB_BG] = mask;
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    switch (mask) {
    case 0:
        break;
    case BANK_C:
        VRAM_C = 0x84;
        break;
    case BANK_H | BANK_I:
        VRAM_I = 0x81;
        /* fall through */
    case BANK_H:
        VRAM_H = 0x81;
        break;
    }
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    VRAM_C = 0x84;
#endif
    EnableVramBanksByMask(VramBanks[GROUP_LCDC]);
}

void SetSubObjBanks(int mask)
{
    VramBanks[GROUP_LCDC] = ~mask & (VramBanks[GROUP_LCDC] | VramBanks[GROUP_SUB_OBJ]);
    VramBanks[GROUP_SUB_OBJ] = mask;
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    switch (mask) {
    case 0:
        break;
    case BANK_D:
        VRAM_D = 0x84;
        break;
    case BANK_I:
        VRAM_I = 0x82;
        break;
    }
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    VRAM_D = 0x84;
#endif
    EnableVramBanksByMask(VramBanks[GROUP_LCDC]);
}
