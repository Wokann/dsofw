#include "arm9/cache.h"
#include "system_language.h"
#include "backlight.h"
#include "color.h"
#include "graphics_resources.h"
#include "ui_sound.h"
#include "boot_menu.h"
#include "dtcm.h"
#include "graphics_load.h"
#include "system_frame.h"

/* Each palette upload reads the low halfword of a separate RGB555 constant.
 * 四处调色板传输各自读取一个常量的低半字。 */
const u32 IntroBackdrop = RGB(31, 31, 31);
const u32 MainBackdrop = RGB(31, 31, 31);
const u32 SubBackdrop = RGB(31, 31, 31);
static const u32 MenuBackdrop = RGB(31, 31, 31);

void ApplyMenuPanels(void);

enum { UP = 64, DOWN = 128, LEFT = 32, RIGHT = 16 };

void InitMenuFocus(struct BootMenu *menu)
{
    int i;
    struct MenuFocus *focus = &menu->focus;
    if (BootMenu.slot1)
        focus->selected = SLOT1;
    else if (BootMenu.slot2)
        focus->selected = SLOT2;
    else
        focus->selected = PICTOCHAT;
    focus->column = PICTOCHAT;
    for (i = 0; i < 4; i++) {
        focus->corners[i].cell = FocusCells[i];
        focus->corners[i].x = FocusPositions[focus->selected][i].x;
        focus->corners[i].y = FocusPositions[focus->selected][i].y;
    }
}

void MoveMenuFocus(struct BootMenu *menu)
{
    struct MenuFocus *focus = &menu->focus;
    int old = focus->selected;
    int up = KeysPressed(UP);
    int down = KeysPressed(DOWN);
    int left = KeysPressed(LEFT);
    int right = KeysPressed(RIGHT);
    int i;

    /* Remember the left/right choice while moving between cartridge rows.
     * 在卡带栏移动时记住左右选择，回到中间一行时恢复对应列。 */
    switch (old) {
    case SLOT1:
        if (down) {
            if (focus->column == PICTOCHAT)
                focus->selected = PICTOCHAT;
            else
                focus->selected = DOWNLOAD_PLAY;
        } else if (left)
            focus->column = PICTOCHAT;
        else if (right)
            focus->column = DOWNLOAD_PLAY;
        break;
    case PICTOCHAT:
    case DOWNLOAD_PLAY:
        if (up && menu->slot1)
            focus->selected = SLOT1;
        else if (down) {
            if (menu->slot2)
                focus->selected = SLOT2;
            else
                focus->selected = SETTINGS;
        } else if (right && old == PICTOCHAT) {
            focus->selected = DOWNLOAD_PLAY;
            focus->column = DOWNLOAD_PLAY;
        } else if (left && old == DOWNLOAD_PLAY) {
            focus->selected = PICTOCHAT;
            focus->column = PICTOCHAT;
        }
        break;
    case SLOT2:
        if (up) {
            if (focus->column == PICTOCHAT)
                focus->selected = PICTOCHAT;
            else
                focus->selected = DOWNLOAD_PLAY;
        } else if (down)
            focus->selected = SETTINGS;
        else if (left)
            focus->column = PICTOCHAT;
        else if (right)
            focus->column = DOWNLOAD_PLAY;
        break;
    case SETTINGS:
        if (up) {
            if (menu->slot2)
                focus->selected = SLOT2;
            else if (focus->column == PICTOCHAT)
                focus->selected = PICTOCHAT;
            else
                focus->selected = DOWNLOAD_PLAY;
        } else if (right)
            focus->selected = ALARM_CLOCK;
        else if (left)
            focus->selected = BACKLIGHT;
        break;
    case ALARM_CLOCK:
        if (left)
            focus->selected = SETTINGS;
        break;
    case BACKLIGHT:
        if (right)
            focus->selected = SETTINGS;
        break;
    }
    if (old != focus->selected)
        PlayUiSound(SFX_FOCUS);
    for (i = 0; i < 4; i++) {
        struct FocusCorner *p = &focus->corners[i];
        const struct FocusPoint *target = &FocusPositions[focus->selected][i];
        p->x = (p->x * 8 + target->x * 2 + 0x800) / 10;
        p->y = (p->y * 8 + target->y * 2 + 0x800) / 10;
    }
}

void BootMenuVBlank(void)
{
    GetDtcm()->irqFlags |= 1;
    if (BootMenu.reloadPalette) {
        int theme = USER_SETTINGS->profile.theme;
    #if defined(EXTEND_PASSME) && !defined(FW_RESIDENT_ABI)
        /* Banks 13 and 14 belong to the two cartridge icons. */
        LoadSubObjPalette(Palette4, 0, 0x1a0);
    #else
        LoadSubObjPalette(Palette4, 0, (u32)Palette5 - (u32)Palette4);
    #endif
        LoadSubObjPalette(BootMenu.banner.content.palette, 0x1c0, 32);
        LoadSubBgPalette(Palette0, 0, (u32)Palette1 - (u32)Palette0);
        LoadSubBgPalette(&MenuBackdrop, 0, 2);
        LoadSubBgPalette(Palette6 + theme * 32, 0x1e0, 32);
        LoadSubObjPalette(Palette6 + theme * 32, 0x1e0, 32);
        BootMenu.reloadPalette = 0;
    }
    if (BootMenu.updateShades) {
        int b = BootMenu.shade2;
        int a = BootMenu.shade1;
        BootMenu.shades = ((u32)(u16)((a << 10) | (a | (a << 5))) << 16)
                        | (u16)((b << 10) | (b | (b << 5)));
        CleanDataCacheRange(&BootMenu.shades, 4);
        LoadSubBgPalette(&BootMenu.shades, 14, 4);
    }
    if (BootMenu.showPanels && !BootMenu.hidePanels)
        ApplyMenuPanels();
    UploadSpriteLists();
}

void BootUiOnLidOpened(void)
{
    BootMenu.alarm.idleFrames = 0;
    if (GetFrameState()->backlightEnabled) {
        if (!GetFrameState()->backlightOn)
        #if defined(NTR)
            SetBacklight(2, 1);
        #elif defined(USG)
            RestoreBacklight();
        #endif
        GetFrameState()->backlightOn = 1;
    }
}

#if defined(EXTEND_PASSME) && !defined(FW_RESIDENT_ABI)
void CopyMenuCardTitle(u16 *dst)
{
    CopyBannerTitle(dst, &BootMenu.banner);
}

#define TITLE_BANNER (*banner)
#define TITLE_TEXT content->titles
void CopyBannerTitle(u16 *dst, const struct CardBanner *banner)
#else
/* Preserve the original instruction layout for fixed-address firmware. */
#define TITLE_BANNER BootMenu.banner
#define TITLE_TEXT BootMenu.banner.content.titles
void CopyMenuCardTitle(u16 *dst)
#endif
{
    int i;
    int language = BootMenu.language;
    const struct BannerContent *content = &TITLE_BANNER.content;
    int count = BANNER_LANGUAGES;

#if FW_REGION == IQUE
    if (TITLE_BANNER.version < 2) {
        if (language > SPANISH)
            language = ENGLISH;
        count = 6;
    }
#endif

    /* Search only when the selected language has no title.
     * 仅在所选语言的标题为空时，才按顺序查找其他语言。 */
    if (!content->titles[language][0]) {
        const short *order;
        if (language == JAPANESE)
            order = JapaneseFallback;
        else if (language == ENGLISH)
            order = EnglishFallback;
    #if FW_REGION == IQUE
        else if (language == CHINESE)
            order = ChineseFallback;
    #elif FW_REGION == KOR
        else if (language == KOREAN)
            order = KoreanFallback;
    #endif
        else
            order = OtherFallback;
        for (i = 0; i < count; i++) {
            int candidate = order[i];
            if (content->titles[candidate][0]) {
                language = candidate;
                break;
            }
        }
    }
    for (i = 0; i < 128; i++)
        dst[i] = TITLE_TEXT[language][i];
    dst[i] = 0;
}
#undef TITLE_BANNER
#undef TITLE_TEXT

void PlayBootChime(void)
{
    if (!GetFrameState()->allowShortcut && BootMenu.birthday)
        PlayUiSound(SFX_BOOT_BIRTHDAY);
    else
        PlayUiSound(SFX_BOOT);
}
