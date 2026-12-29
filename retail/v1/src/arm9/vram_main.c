#include "vram_banks.h"

/* V3 assigns banks A–D to main BG, main OBJ, sub BG and sub OBJ.
 * V3 将 A–D 分别分给主背景、主精灵、副背景和副精灵。 */
void SetMainBgBanks(int mask)
{
    VramBanks[GROUP_LCDC] = ~mask & (VramBanks[GROUP_LCDC] | VramBanks[GROUP_MAIN_BG]);
    VramBanks[GROUP_MAIN_BG] = mask;
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    switch (mask) {
    case 0:
        break;
    case BANK_D:
        VRAM_D = 0x81;
        break;
    case BANK_C | BANK_D:
        VRAM_D = 0x89;
        /* fall through */
    case BANK_C:
        VRAM_C = 0x81;
        break;
    case BANK_B | BANK_C | BANK_D:
        VRAM_D = 0x91;
        /* fall through */
    case BANK_B | BANK_C:
        VRAM_C = 0x89;
        /* fall through */
    case BANK_B:
        VRAM_B = 0x81;
        break;
    case BANK_A | BANK_B | BANK_C | BANK_D:
        VRAM_D = 0x99;
        /* fall through */
    case BANK_A | BANK_B | BANK_C:
        VRAM_C = 0x91;
        /* fall through */
    case BANK_A | BANK_B:
        VRAM_B = 0x89;
        /* fall through */
    case BANK_A:
        VRAM_A = 0x81;
        break;
    case BANK_A | BANK_B | BANK_D:
        VRAM_A = 0x81;
        VRAM_B = 0x89;
        VRAM_D = 0x91;
        break;
    case BANK_A | BANK_C | BANK_D:
        VRAM_D = 0x91;
        /* fall through */
    case BANK_A | BANK_C:
        VRAM_A = 0x81;
        VRAM_C = 0x89;
        break;
    case BANK_A | BANK_D:
        VRAM_A = 0x81;
        VRAM_D = 0x89;
        break;
    case BANK_B | BANK_D:
        VRAM_B = 0x81;
        VRAM_D = 0x89;
        break;
    case BANK_E | BANK_F | BANK_G:
        VRAM_G = 0x99;
        /* fall through */
    case BANK_E | BANK_F:
        VRAM_F = 0x91;
        /* fall through */
    case BANK_E:
        VRAM_E = 0x81;
        break;
    case BANK_E | BANK_G:
        VRAM_G = 0x91;
        VRAM_E = 0x81;
        break;
    case BANK_F | BANK_G:
        VRAM_G = 0x89;
        /* fall through */
    case BANK_F:
        VRAM_F = 0x81;
        break;
    case BANK_G:
        VRAM_G = 0x81;
        break;
    }
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    VRAM_A = 0x81;
#endif
    EnableVramBanksByMask(VramBanks[GROUP_LCDC]);
}

void SetMainObjBanks(int mask)
{
    VramBanks[GROUP_LCDC] = ~mask & (VramBanks[GROUP_LCDC] | VramBanks[GROUP_MAIN_OBJ]);
    VramBanks[GROUP_MAIN_OBJ] = mask;
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    switch (mask) {
    case 0:
        break;
    case BANK_A | BANK_B:
        VRAM_B = 0x8a;
        /* fall through */
    case BANK_A:
        VRAM_A = 0x82;
        break;
    case BANK_B:
        VRAM_B = 0x82;
        break;
    case BANK_E | BANK_F | BANK_G:
        VRAM_G = 0x9a;
        /* fall through */
    case BANK_E | BANK_F:
        VRAM_F = 0x92;
        /* fall through */
    case BANK_E:
        VRAM_E = 0x82;
        break;
    case BANK_E | BANK_G:
        VRAM_G = 0x92;
        VRAM_E = 0x82;
        break;
    case BANK_F | BANK_G:
        VRAM_G = 0x8a;
        /* fall through */
    case BANK_F:
        VRAM_F = 0x82;
        break;
    case BANK_G:
        VRAM_G = 0x82;
        break;
    }
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    VRAM_B = 0x82;
#endif
    EnableVramBanksByMask(VramBanks[GROUP_LCDC]);
}
