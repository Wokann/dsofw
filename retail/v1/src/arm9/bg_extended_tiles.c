#include "bg_control.h"
#include "bg_registers.h"

unsigned char *TryGetMainBg2CharacterBase(void)
{
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    int mode = MAIN_DISPLAY & BG_MODE;
    unsigned control = MAIN_BG(2);

    if (mode < 5 || !(control & BITMAP))
        return (unsigned char *)(MAIN_VRAM + MAIN_TILE_OFFSET + TILE_BLOCK(control) * 0x4000);
    return 0;
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    unsigned control = MAIN_BG(2);
    return (unsigned char *)(MAIN_VRAM + MAIN_TILE_OFFSET + TILE_BLOCK(control) * 0x4000);
#endif
}

unsigned char *TryGetSubBg2CharacterBase(void)
{
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    int mode = SUB_DISPLAY & BG_MODE;
    unsigned control = SUB_BG(2);

    if (mode < 5 || !(control & BITMAP))
        return (unsigned char *)(SUB_VRAM + TILE_BLOCK(control) * 0x4000);
    return 0;
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    unsigned control = SUB_BG(2);
    return (unsigned char *)(SUB_VRAM + TILE_BLOCK(control) * 0x4000);
#endif
}

unsigned char *TryGetMainBg3CharacterBase(void)
{
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    int mode = MAIN_DISPLAY & BG_MODE;
    unsigned control = MAIN_BG(3);

    if (mode < 3 || (mode < 6 && !(control & BITMAP)))
        return (unsigned char *)(MAIN_VRAM + MAIN_TILE_OFFSET + TILE_BLOCK(control) * 0x4000);
    return 0;
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    unsigned control = MAIN_BG(3);
    return (unsigned char *)(MAIN_VRAM + MAIN_TILE_OFFSET + TILE_BLOCK(control) * 0x4000);
#endif
}

unsigned char *TryGetSubBg3CharacterBase(void)
{
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    int mode = SUB_DISPLAY & BG_MODE;
    unsigned control = SUB_BG(3);

    if (mode < 3 || (mode < 6 && !(control & BITMAP)))
        return (unsigned char *)(SUB_VRAM + TILE_BLOCK(control) * 0x4000);
    return 0;
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    unsigned control = SUB_BG(3);
    return (unsigned char *)(SUB_VRAM + TILE_BLOCK(control) * 0x4000);
#endif
}
