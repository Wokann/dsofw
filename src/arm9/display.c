#include "nitro/mi.h"
#include "types.h"
#include "dma.h"
#include "vram_banks.h"

#define REG16(addr) (*(volatile u16 *)(addr))
#define MAIN_DISPLAY (*(volatile u32 *)0x04000000)
#define SUB_DISPLAY  (*(volatile u32 *)0x04001000)
#define DISPSTAT REG16(0x04000004)
#define POWER_CONTROL REG16(0x04000304)
#define DISPLAY_MODE 0x00030000
#define VBLANK_IRQ 8

u16 DisplayEnabled = 1;
u32 GraphicsDmaChannel = 3;

u16 SavedDisplayMode __attribute__((aligned(4)));
u16 VramBanks[13] __attribute__((aligned(4)));

void ClearVramBanks(void);
unsigned DisableVramBanks(u16 *banks);

unsigned DisableVramBanks(u16 *banks)
{
    unsigned mask = *banks;

    *banks = 0;
    if (mask & BANK_A)
        VRAM_A = 0;
    if (mask & BANK_B)
        VRAM_B = 0;
    if (mask & BANK_C)
        VRAM_C = 0;
    if (mask & BANK_D)
        VRAM_D = 0;
    if (mask & BANK_E)
        VRAM_E = 0;
    if (mask & BANK_F)
        VRAM_F = 0;
    if (mask & BANK_G)
        VRAM_G = 0;
    if (mask & BANK_H)
        VRAM_H = 0;
    if (mask & BANK_I)
        VRAM_I = 0;
    return mask;
}

unsigned DisableMainBgBanks(void)
{
    return DisableVramBanks(&VramBanks[GROUP_MAIN_BG]);
}

unsigned DisableMainObjBanks(void)
{
    return DisableVramBanks(&VramBanks[GROUP_MAIN_OBJ]);
}

unsigned DisableVramGroup3(void)
{
    return DisableVramBanks(&VramBanks[3]);
}

unsigned DisableLcdcBanks(void)
{
    return DisableVramBanks(&VramBanks[GROUP_LCDC]);
}

unsigned DisableSubBgBanks(void)
{
    return DisableVramBanks(&VramBanks[GROUP_SUB_BG]);
}

unsigned DisableSubObjBanks(void)
{
    return DisableVramBanks(&VramBanks[GROUP_SUB_OBJ]);
}

void ClearVramBanks(void)
{
    VramBanks[GROUP_LCDC] = 0;
    VramBanks[GROUP_MAIN_BG] = 0;
    VramBanks[GROUP_MAIN_OBJ] = 0;
    VramBanks[3] = 0;
    VramBanks[4] = 0;
    VramBanks[5] = 0;
    VramBanks[6] = 0;
    VramBanks[7] = 0;
    VramBanks[8] = 0;
    VramBanks[GROUP_SUB_BG] = 0;
    VramBanks[GROUP_SUB_OBJ] = 0;
    VramBanks[11] = 0;
    VramBanks[12] = 0;

    *(volatile u32 *)VRAM_CONTROL = 0;
    REG8(VRAM_CONTROL + 4) = 0;
    REG8(VRAM_CONTROL + 5) = 0;
    REG8(VRAM_CONTROL + 6) = 0;
    REG16(VRAM_CONTROL + 8) = 0;
}

void InitDisplay(void)
{
    POWER_CONTROL |= 0x8000;
    POWER_CONTROL = (POWER_CONTROL & ~0x20e) | 0x20e;
    POWER_CONTROL |= 1;
    ClearVramBanks();
    DISPSTAT = 0;
    MAIN_DISPLAY = 0;

#if FW_REGION == INTL && FW_INTL_VERSION < 3
    if (GraphicsDmaChannel != ~0UL) {
        DmaFill32(GraphicsDmaChannel, (void *)0x04000008, 0, 0x60);
        REG16(0x0400006c) = 0;
        DmaFill32(GraphicsDmaChannel, (void *)0x04001000, 0, 0x70);
    } else
#endif
    {
        volatile u32 mainFill = 0;
        volatile u32 subFill;

        MIi_CpuClear32(mainFill, (void *)0x04000008, 0x60);
        REG16(0x0400006c) = 0;
        subFill = 0;
        MIi_CpuClear32(subFill, (void *)0x04001000, 0x70);
    }

    /* Identity matrices for both affine layers. / 两个引擎的仿射背景均使用单位矩阵。 */
    REG16(0x04000020) = 0x100;
    REG16(0x04000026) = 0x100;
    REG16(0x04000030) = 0x100;
    REG16(0x04000036) = 0x100;
    REG16(0x04001020) = 0x100;
    REG16(0x04001026) = 0x100;
    REG16(0x04001030) = 0x100;
    REG16(0x04001036) = 0x100;
}

unsigned SetVBlankIrq(int enabled)
{
    unsigned previous = DISPSTAT & VBLANK_IRQ;

    if (enabled)
        DISPSTAT |= VBLANK_IRQ;
    else
        DISPSTAT &= ~VBLANK_IRQ;
    return previous;
}

void DisableMainDisplay(void)
{
    u32 control = MAIN_DISPLAY;

    DisplayEnabled = 0;
    SavedDisplayMode = (control & DISPLAY_MODE) >> 16;
    MAIN_DISPLAY = control & ~DISPLAY_MODE;
}

void EnableMainDisplay(void)
{
    DisplayEnabled = 1;
    if (SavedDisplayMode)
        MAIN_DISPLAY = (MAIN_DISPLAY & ~DISPLAY_MODE) | (SavedDisplayMode << 16);
    else
        MAIN_DISPLAY = MAIN_DISPLAY | 0x10000;
}

void SetMainDisplayMode(unsigned displayMode, unsigned bgMode, unsigned bg0Is3D)
{
    u32 control = MAIN_DISPLAY;

    SavedDisplayMode = displayMode;
    if (!DisplayEnabled)
        displayMode = 0;
    MAIN_DISPLAY = (bg0Is3D << 3) | (bgMode | ((control & ~0x000f000fUL) | (displayMode << 16)));
    if (!SavedDisplayMode)
        DisplayEnabled = 0;
}

void SetSubBgMode(unsigned mode)
{
    SUB_DISPLAY = (SUB_DISPLAY & ~7UL) | mode;
}

void SetMasterBrightness(volatile u16 *reg, int brightness)
{
    if (!brightness)
        *reg = 0;
    else if (brightness > 0)
        *reg = brightness | 0x4000;
    else
        *reg = -brightness | 0x8000;
}
