#include "bg_control.h"
#include "bg_registers.h"

#pragma thumb off

/* V3 always computes tile and map addresses in tiled mode.
 * V3 按瓦片模式计算字符和地图地址，不再区分位图模式。 */
unsigned char *ResolveMainBg2TilemapAddress(void)
{
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    unsigned mode = MAIN_DISPLAY & BG_MODE;
    unsigned control = MAIN_BG(2);
    unsigned offset = MAIN_MAP_OFFSET;
    unsigned block = MAP_BLOCK(control);

    switch (mode) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
        return (unsigned char *)(MAIN_VRAM + offset + block * 0x800);
    case 5:
        if (control & BITMAP)
            return (unsigned char *)(MAIN_VRAM + block * 0x4000);
        return (unsigned char *)(MAIN_VRAM + offset + block * 0x800);
    case 6:
        return (unsigned char *)MAIN_VRAM;
    default:
        return 0;
    }
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    unsigned control = MAIN_BG(2);
    return (unsigned char *)(MAIN_VRAM + MAIN_MAP_OFFSET + MAP_BLOCK(control) * 0x800);
#endif
}

#pragma thumb on

unsigned char *ResolveSubBg2TilemapAddress(void)
{
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    unsigned mode = SUB_DISPLAY & BG_MODE;
    unsigned control = SUB_BG(2);
    unsigned block = MAP_BLOCK(control);

    switch (mode) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
        return (unsigned char *)(SUB_VRAM + block * 0x800);
    case 5:
        if (control & BITMAP)
            return (unsigned char *)(SUB_VRAM + block * 0x4000);
        return (unsigned char *)(SUB_VRAM + block * 0x800);
    case 6:
        return 0;
    default:
        return 0;
    }
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    unsigned control = SUB_BG(2);
    return (unsigned char *)(SUB_VRAM + MAP_BLOCK(control) * 0x800);
#endif
}

#pragma thumb off

unsigned char *ResolveMainBg3TilemapAddress(void)
{
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    unsigned mode = MAIN_DISPLAY & BG_MODE;
    unsigned control = MAIN_BG(3);
    unsigned offset = MAIN_MAP_OFFSET;
    unsigned block = MAP_BLOCK(control);

    switch (mode) {
    case 0:
    case 1:
    case 2:
        return (unsigned char *)(MAIN_VRAM + offset + block * 0x800);
    case 3:
    case 4:
    case 5:
        if (control & BITMAP)
            return (unsigned char *)(MAIN_VRAM + block * 0x4000);
        return (unsigned char *)(MAIN_VRAM + offset + block * 0x800);
    case 6:
        return 0;
    default:
        return 0;
    }
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    unsigned control = MAIN_BG(3);
    return (unsigned char *)(MAIN_VRAM + MAIN_MAP_OFFSET + MAP_BLOCK(control) * 0x800);
#endif
}

#pragma thumb on

unsigned char *ResolveSubBg3TilemapAddress(void)
{
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    unsigned mode = SUB_DISPLAY & BG_MODE;
    unsigned control = SUB_BG(3);
    unsigned block = MAP_BLOCK(control);

    switch (mode) {
    case 0:
    case 1:
    case 2:
        return (unsigned char *)(SUB_VRAM + block * 0x800);
    case 3:
    case 4:
    case 5:
        if (control & BITMAP)
            return (unsigned char *)(SUB_VRAM + block * 0x4000);
        return (unsigned char *)(SUB_VRAM + block * 0x800);
    case 6:
        return 0;
    default:
        return 0;
    }
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    unsigned control = SUB_BG(3);
    return (unsigned char *)(SUB_VRAM + MAP_BLOCK(control) * 0x800);
#endif
}
