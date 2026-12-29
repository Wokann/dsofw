#include "nitro/mi.h"
#include "boot_launch.h"
#include "system_language.h"
#include "graphics_resources.h"
#include "lid.h"
#include "dialog.h"
#include "boot_menu.h"
#include "cell_layouts.h"
#include "graphics_load.h"
#include "health_text.h"
#include "messages.h"
#include "system_frame.h"
#include "text_layouts.h"
#include "ui_controls.h"
#include "ui_flags.h"

#define MAIN_DISPLAY (*(volatile u32 *)0x04000000)
#define MAIN_BG(n) (*(volatile u16 *)(0x04000008 + (n) * 2))
#define MAIN_SCROLL(n) (*(volatile u32 *)(0x04000010 + (n) * 4))
#define SUB_DISPLAY (*(volatile u32 *)0x04001000)
#define SUB_BG(n) (*(volatile u16 *)(0x04001008 + (n) * 2))
#define SUB_SCROLL(n) (*(volatile u32 *)(0x04001010 + (n) * 4))
#define SUB_BLEND ((volatile u32 *)0x04001050)
#define SUB_MAPS ((u8 *)0x06200000)

void *ZeroBytes(void *dst, unsigned size);
void ReadCurrentDate(struct Date *date);
void DisableMainDisplay(void);
void EnableMainDisplay(void);
void AddLcdcBanks(unsigned mask);
unsigned DisableLcdcBanks(void);
void SetMainBgBanks(int mask);
void SetMainObjBanks(int mask);
void SetSubBgBanks(int mask);
void SetSubObjBanks(int mask);
void SetMainDisplayMode(unsigned displayMode, unsigned bgMode, unsigned bg0Is3D);
void SetSubBgMode(unsigned mode);
void LoadCardLogo(void);
int IsSlot2Present(void);
void InitSubScreenText(void *context, int bg);
void SetAlphaBlend(volatile u32 *control, unsigned first, unsigned second, unsigned eva, unsigned evb);
void Arm9SetIrqHandlers(u32 bits, void (*handler)(void));
u32 Arm9EnableIrqs(u32 bits);
unsigned SetVBlankIrq(int enabled);

void InitBootMenu(void)
{
#ifndef EXTEND_HOTPLUG
    u16 title[129];
#endif
    struct Date date;
    volatile u32 clearOam, clearMenu;
#if FW_REGION == IQUE || FW_REGION == KOR || defined(NTR)
    volatile u32 clearVram;
#endif
    volatile u32 clearPalette;
    int i;
    struct TextContext *context;

    InitInputState();
    UpdateInputState();
    clearMenu = 0;
    MIi_CpuClearFast(clearMenu, &BootMenu, sizeof(BootMenu));
    ResetCardButtons(&BootMenu.buttons);
    for (i = 0; i < 5; i++)
        BootMenu.tiles[i].config = MenuButtons[i];
    BootMenu.nextState = BROWSE_MENU;
    BootMenu.action = -1;
    BootMenu.shade1 = 31;
    BootMenu.shade2 = 31;
    BootMenu.language = SYSTEM_LANGUAGE;
    SetMessageLanguage(BootMenu.language);
    ReadCurrentDate(&date);
    const struct Birthday *birthday = &USER_SETTINGS->profile.birthday;
    BootMenu.birthday = date.month == birthday->month
                     && date.day == birthday->day;

    DisableMainDisplay();
    SUB_DISPLAY &= ~0x10000;
#if FW_REGION == IQUE || FW_REGION == KOR || defined(NTR)
    AddLcdcBanks(0x1ff);
    clearVram = 0;
    MIi_CpuClearFast(clearVram, (void *)0x06800000, 0xa4000);
    DisableLcdcBanks();
#endif
    clearOam = 0xc0;
    MIi_CpuClearFast(clearOam, (void *)0x07000400, 0x400);
    clearPalette = 0;
    MIi_CpuClearFast(clearPalette, (void *)0x05000400, 0x400);

    SetMainBgBanks(1);
    SetMainObjBanks(2);
    SetMainDisplayMode(1, 0, 0);
    MAIN_BG(1) = (MAIN_BG(1) & 0x43) | 8;
    MAIN_BG(1) &= ~3;
    MAIN_SCROLL(1) = 0;
    MAIN_DISPLAY = (MAIN_DISPLAY & ~0x1f00) | 0x1000;
    LoadMainBg1Tiles(BgTiles0, 0, (u32)BgTiles1 - (u32)BgTiles0);
    LoadMainBgPalette(Palette0, 0, (u32)Palette1 - (u32)Palette0);
    LoadMainBg1Tilemap(BgMap2, 0, (u32)BgMap3 - (u32)BgMap2);
    LoadMainObjPalette(Palette8, 0, (u32)Palette8_End - (u32)Palette8);
    LoadMainBgPalette(&MainBackdrop, 0, 2);

    SetSubBgBanks(4);
    SetSubObjBanks(8);
    SetSubBgMode(0);
    SUB_BG(0) = (SUB_BG(0) & 0x43) | 0x1018;
    SUB_BG(0) &= ~3;
    SUB_BG(0) &= ~0x40;
    SUB_SCROLL(0) = 0;
    SUB_BG(1) = (SUB_BG(1) & 0x43) | 0x4110;
    SUB_BG(1) = (SUB_BG(1) & ~3) | 3;
    SUB_BG(1) &= ~0x40;
    SUB_SCROLL(1) = (25 << 16) | 17;
    SUB_BG(3) = (SUB_BG(3) & 0x43) | 0x810;
    SUB_BG(3) &= ~3;
    SUB_BG(3) &= ~0x40;
    SUB_SCROLL(3) = 0;
    MAIN_DISPLAY = (MAIN_DISPLAY & ~0x300010) | 0x200010;
    SUB_DISPLAY = (SUB_DISPLAY & ~0x300010) | 0x200010;

    LoadSubBg1Tiles(BgTiles0, 0, (u32)BgTiles1 - (u32)BgTiles0);
    /* Each 64-tile row spans the two 32-column screen blocks.
     * 每行 64 个图块，左右两半分别写入两个 32 列的屏幕块。 */
    for (i = 0; i < 32; i++) {
        LoadSubBg1Tilemap(MenuBackgroundMap[i], i * 64, 64);
        LoadSubBg1Tilemap((const u8 *)&MenuBackgroundMap + (i * 2 + 1) * 64, i * 64 + 0x800, 64);
    }
    InitDialogTilemap();
    MIi_CpuCopy32(BgMap0, SUB_MAPS, (u32)BgMap0_End - (u32)BgMap0);
    MIi_CpuCopy32(BgMap6, SUB_MAPS + 0x3000, (u32)BgMap6_End - (u32)BgMap6);
    MIi_CpuCopy32(BgMap5, SUB_MAPS + 0x3800, (u32)BgMap5_End - (u32)BgMap5);
    MIi_CpuCopy32(BgMap1, SUB_MAPS + 0x4800, (u32)BgMap1_End - (u32)BgMap1);
    InitSpriteList(GetSubSpriteList());
    LoadSpriteResource(GetSubSpriteList(), &MenuCells);
    LoadSpriteResource(GetSubSpriteList(), &MenuOverlayCells);
    LoadSpriteResource(GetMainSpriteList(), GetBootLogoCells());

    InitDialogChoices(37, 41, 6);
    ResetDialogPanel();
    context = ResetSubTextContext();
    InitTextContext(context, GetCellTileSize(&MenuCells) + GetCellTileSize(&MenuOverlayCells));
    InitDialogChoiceText(context);
    InitDialogText(context);
    for (i = 0; i < 5; i++) {
        if (BootMenu.tiles[i].config.message >= 0)
            InitMessageBox(context, &BootMenu.tiles[i].label, &TextLayouts.boot, BootMenu.tiles[i].config.message);
    }

    BootMenu.slot1 = (BOOT_FLAGS & 2) ? 1 : 0;
    if (BootMenu.slot1) {
    #ifdef EXTEND_HOTPLUG
        ShowMenuCardBanner();
    #else
        ZeroBytes(title, sizeof(title));
        CopyCardBanner(&BootMenu.banner);
        LoadSubObjTiles(BootMenu.banner.content.tiles, 0x1fe00, 512);
        CopyMenuCardTitle(title);
        DrawMessageText(&BootMenu.tiles[SLOT1].label, title);
    #endif
        LoadCardLogo();
    } else {
        DrawMessage(&BootMenu.tiles[SLOT1].label, &TextLayouts.boot, 45);
        BootMenu.tiles[SLOT1].label.palette = 4;
    }

    /* A detected Slot-2 cartridge need not be bootable.
     * Slot-2 的插入检测与启动标志分别决定菜单提示和能否选择。 */
    BootMenu.slot2 = (BOOT_FLAGS & 1) ? 1 : 0;
    if (BootMenu.slot2) {
        DrawMessage(&BootMenu.tiles[SLOT2].label, &TextLayouts.boot, 47);
    } else {
        BootMenu.slot2Present = IsSlot2Present();
        if (BootMenu.slot2Present)
            DrawMessage(&BootMenu.tiles[SLOT2].label, &TextLayouts.boot, 49);
        else {
            DrawMessage(&BootMenu.tiles[SLOT2].label, &TextLayouts.boot, 48);
            BootMenu.tiles[SLOT2].label.palette = 4;
        }
    }

    InitMessageBox(context, &BootMenu.alarm.text, &TextLayouts.alarm, 97);
    /* The shortcut path starts with sprites only. The normal path also
     * displays the localised health warning on sub BG0.
     * 快捷路径先显示精灵，常规路径同时在副引擎 BG0 显示对应语言的健康提示。 */
    if (GetFrameState()->allowShortcut) {
        BootMenu.showLogo = 1;
        SUB_DISPLAY = (SUB_DISPLAY & ~0x1f00) | 0x1000;
        LoadSubObjPalette(Palette4, 0, (u32)Palette5 - (u32)Palette4);
        LoadSubBgPalette(Palette0, 0, (u32)Palette1 - (u32)Palette0);
        LoadSubBgPalette(&IntroBackdrop, 0, 2);
        BootMenu.state = WAIT_FOR_INPUT;
    } else {
        const void *text = 0;
        switch (BootMenu.language) {
        case JAPANESE:
    #if FW_REGION == IQUE
        case CHINESE:
    #endif
            text = &HealthText.primary;
            BootMenu.layout = &HealthCells.primary;
            break;
        case ENGLISH:
            text = &HealthText.english;
            BootMenu.layout = &HealthCells.english;
            break;
        case FRENCH:
            text = &HealthText.french;
            BootMenu.layout = &HealthCells.french;
            break;
        case GERMAN:
            text = &HealthText.german;
            BootMenu.layout = &HealthCells.german;
            break;
    #ifdef EXTEND_8_LANGUAGES
        case CHINESE:
            text = &HealthText.chinese;
            BootMenu.layout = &HealthCells.chinese;
            break;
        case KOREAN:
            text = &HealthText.korean;
            BootMenu.layout = &HealthCells.korean;
            break;
    #endif
    #if FW_REGION == INTL || FW_REGION == IQUE || defined(EXTEND_8_LANGUAGES)
        case ITALIAN:
            text = &HealthText.italian;
    #elif FW_REGION == KOR
        case KOREAN:
            text = &HealthText.korean;
    #endif
            BootMenu.layout = &HealthCells.italian;
            break;
        case SPANISH:
            text = &HealthText.spanish;
            BootMenu.layout = &HealthCells.spanish;
            break;
        }
        InitSubScreenText((void *)text, 1);
        BootMenu.updateShades = 1;
        BootMenu.showLogo = 1;
        BootMenu.state = FADE_IN_WARNING;
        LoadSubObjPalette(Palette7, 0, (u32)Palette7_End - (u32)Palette7);
        LoadSubBgPalette(Palette7, 0, (u32)Palette7_End - (u32)Palette7);
        LoadSubBgPalette(&SubBackdrop, 0, 2);
        SUB_DISPLAY = (SUB_DISPLAY & ~0x1f00) | 0x1100;
        SetAlphaBlend(SUB_BLEND, 1, 32, 0, 16);
    }

    InitMenuFocus(&BootMenu);
    InitBootAnimation(&BootMenu.animation);
    InitAlarmUi(&BootMenu.alarm, 18, 8);
    SetLidOpenedCallback(BootUiOnLidOpened);
    Arm9SetIrqHandlers(1, BootMenuVBlank);
    Arm9EnableIrqs(1);
    SetVBlankIrq(1);
    EnableMainDisplay();
    SUB_DISPLAY |= 0x10000;
}
