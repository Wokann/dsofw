#include "bg_control.h"
#include "bg_registers.h"

unsigned char *TryGetMainBg2CharacterBase(void)
{
    int mode = MAIN_DISPLAY & BG_MODE;
    unsigned control = MAIN_BG(2);

    if (mode < 5 || !(control & BITMAP))
        return (unsigned char *)(MAIN_VRAM + MAIN_TILE_OFFSET + TILE_BLOCK(control) * 0x4000);
    return 0;
}

unsigned char *TryGetSubBg2CharacterBase(void)
{
    int mode = SUB_DISPLAY & BG_MODE;
    unsigned control = SUB_BG(2);

    if (mode < 5 || !(control & BITMAP))
        return (unsigned char *)(SUB_VRAM + TILE_BLOCK(control) * 0x4000);
    return 0;
}

unsigned char *TryGetMainBg3CharacterBase(void)
{
    int mode = MAIN_DISPLAY & BG_MODE;
    unsigned control = MAIN_BG(3);

    if (mode < 3 || (mode < 6 && !(control & BITMAP)))
        return (unsigned char *)(MAIN_VRAM + MAIN_TILE_OFFSET + TILE_BLOCK(control) * 0x4000);
    return 0;
}

unsigned char *TryGetSubBg3CharacterBase(void)
{
    int mode = SUB_DISPLAY & BG_MODE;
    unsigned control = SUB_BG(3);

    if (mode < 3 || (mode < 6 && !(control & BITMAP)))
        return (unsigned char *)(SUB_VRAM + TILE_BLOCK(control) * 0x4000);
    return 0;
}
