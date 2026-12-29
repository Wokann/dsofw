#include "bg_control.h"
#include "bg_registers.h"

unsigned char *GetMainBg0CharacterBase(void)
{
    unsigned block = TILE_BLOCK(MAIN_BG(0)) * 0x4000;

    return (unsigned char *)(MAIN_VRAM + MAIN_TILE_OFFSET + block);
}

unsigned char *GetSubBg0CharacterBase(void)
{
    return (unsigned char *)(SUB_VRAM + TILE_BLOCK(SUB_BG(0)) * 0x4000);
}

unsigned char *GetMainBg1CharacterBase(void)
{
    unsigned block = TILE_BLOCK(MAIN_BG(1)) * 0x4000;

    return (unsigned char *)(MAIN_VRAM + MAIN_TILE_OFFSET + block);
}

unsigned char *GetSubBg1CharacterBase(void)
{
    return (unsigned char *)(SUB_VRAM + TILE_BLOCK(SUB_BG(1)) * 0x4000);
}
