#ifndef VRAM_BANKS_H
#define VRAM_BANKS_H

#define REG8(addr) (*(volatile unsigned char *)(addr))
#define VRAM_CONTROL 0x04000240

/* Each entry is a mask of banks A–I. Slot 0 holds LCDC banks.
 * 各项记录显存块 A–I 的分配，首项为 LCDC 直接访问的显存块。 */
enum VramGroup {
    GROUP_LCDC = 0,
    GROUP_MAIN_BG = 1,
    GROUP_MAIN_OBJ = 2,
    GROUP_SUB_BG = 9,
    GROUP_SUB_OBJ = 10
};

#define VRAM_A REG8(VRAM_CONTROL + 0)
#define VRAM_B REG8(VRAM_CONTROL + 1)
#define VRAM_C REG8(VRAM_CONTROL + 2)
#define VRAM_D REG8(VRAM_CONTROL + 3)
#define VRAM_E REG8(VRAM_CONTROL + 4)
#define VRAM_F REG8(VRAM_CONTROL + 5)
#define VRAM_G REG8(VRAM_CONTROL + 6)
#define VRAM_H REG8(VRAM_CONTROL + 8)
#define VRAM_I REG8(VRAM_CONTROL + 9)

enum {
    BANK_A = 1 << 0, BANK_B = 1 << 1, BANK_C = 1 << 2,
    BANK_D = 1 << 3, BANK_E = 1 << 4, BANK_F = 1 << 5,
    BANK_G = 1 << 6, BANK_H = 1 << 7, BANK_I = 1 << 8
};

extern unsigned short VramBanks[13];

void EnableVramBanksByMask(unsigned mask);
void AddLcdcBanks(unsigned mask);
void SetMainBgBanks(int mask);
void SetMainObjBanks(int mask);
void SetSubBgBanks(int mask);
void SetSubObjBanks(int mask);

#endif
