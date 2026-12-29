#include "vram_banks.h"

void AddLcdcBanks(unsigned mask)
{
    VramBanks[GROUP_LCDC] |= mask;
    EnableVramBanksByMask(mask);
}
