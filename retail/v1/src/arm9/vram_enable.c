#include "vram_banks.h"

void EnableVramBanksByMask(unsigned mask)
{
    if (mask & BANK_A)
        VRAM_A = 0x80;
    if (mask & BANK_B)
        VRAM_B = 0x80;
    if (mask & BANK_C)
        VRAM_C = 0x80;
    if (mask & BANK_D)
        VRAM_D = 0x80;
    if (mask & BANK_E)
        VRAM_E = 0x80;
    if (mask & BANK_F)
        VRAM_F = 0x80;
    if (mask & BANK_G)
        VRAM_G = 0x80;
    if (mask & BANK_H)
        VRAM_H = 0x80;
    if (mask & BANK_I)
        VRAM_I = 0x80;
}
