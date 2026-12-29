#include "bg_control.h"
#include "bg_registers.h"

void SetAlphaBlend(volatile unsigned long *control, unsigned first, unsigned second,
                   unsigned eva, unsigned evb)
{
    *control = (first | 0x40 | (second << 8)) | ((eva | (evb << 8)) << 16);
}

void SetBrightnessBlend(volatile unsigned short *control, unsigned targets, int amount)
{
    if (amount < 0) {
        control[0] = targets | 0xc0;
        control[2] = -amount;
    } else {
        control[0] = targets | 0x80;
        control[2] = amount;
    }
}

unsigned char *GetMainBg0TilemapBase(void)
{
    unsigned block = MAP_BLOCK(MAIN_BG(0)) * 0x800;

    return (unsigned char *)(MAIN_VRAM + MAIN_MAP_OFFSET + block);
}

unsigned char *GetSubBg0TilemapBase(void)
{
    return (unsigned char *)(SUB_VRAM + MAP_BLOCK(SUB_BG(0)) * 0x800);
}

unsigned char *GetMainBg1TilemapBase(void)
{
    unsigned block = MAP_BLOCK(MAIN_BG(1)) * 0x800;

    return (unsigned char *)(MAIN_VRAM + MAIN_MAP_OFFSET + block);
}

unsigned char *GetSubBg1TilemapBase(void)
{
    return (unsigned char *)(SUB_VRAM + MAP_BLOCK(SUB_BG(1)) * 0x800);
}
