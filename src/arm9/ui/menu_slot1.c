#ifdef EXTEND_HOTPLUG
#include "arm9/cache.h"
#include "boot_info.h"
#include "boot_transfer.h"
#include "messages.h"
#include "boot_menu.h"
#include "graphics_load.h"
#include "game_patch.h"
#include "nitro/mi.h"
#include "system_frame.h"
#include "text_layouts.h"
extern struct CardBanner CachedBanner;
extern int BannerAvailable;
int ProbeMenuCard(u32 *header, u32 *chipId);
void ConstrainNdsHeaderImageLoadRanges(void);
void UpdateCardFlags(u32 mask, u32 value);
u32 Arm9SwiGetCrc16(u32 seed, const void *data, u32 size);
void CancelMenuCardSelection(int slot);

#if (FW_REGION == INTL && FW_INTL_VERSION == 7) || (FW_REGION == IQUE && FW_IQUE_VERSION == 2) || FW_REGION == KOR
#define MENU_CARD_TRAILER
u32 MenuTrailer[128];
#endif
static u32 rawHeader[128];
/* Only the menu owns this identity until the normal loader takes over.
 * 新卡身份只供菜单使用，不作为程序已装载的凭据。 */
static u32 previewChipId;
static struct CardHeader previewHeader;
static int slot1Confirmed;
static unsigned slot1Started;
static unsigned retryDelay;
static int iconDirty;
static int previewRead;
static unsigned bannerAttempts;
static unsigned mountedMisses;

void UploadPendingMenuIcon(void)
{
    const struct BannerContent *icon = &BootMenu.banner.content;
    if (!iconDirty)
        return;
    iconDirty = 0;
    CleanDataCacheRange(icon, sizeof(icon->tiles) + sizeof(icon->palette));
    LoadSubObjTiles(icon->tiles, 0x1fe00, sizeof(icon->tiles));
    LoadSubObjPalette(icon->palette, 0x1c0, sizeof(icon->palette));
}

static void ClearMenuIcon(void)
{
    MIi_CpuClear16(0, &BootMenu.banner, sizeof(BootMenu.banner));
    iconDirty = 1;
}

/* A header is not a loaded game. Drop the launch flags before replacing it.
 * 新卡头不代表程序已装载。先撤销旧卡的启动状态。 */
static void ResetSlot1Load(void)
{
    struct FrameState *state = GetFrameState();
    UpdateCardFlags(BOOT_HAS_SLOT1 | BOOT_SLOT1_READY | BOOT_LOGO_ERROR | BOOT_CARD_EVENTS, 0);
    state->autoSlot1 = state->forceSlot1 = 0;
    BootMenu.slot1 = 0;
    previewChipId = 0;
    CancelMenuCardSelection(SLOT1);
    BOOT_SHARED->originalArm7Address = 0;
#ifdef MENU_CARD_TRAILER
    PATCH_MODE = 0;
#endif
    BannerAvailable = 0;
    MIi_CpuClear16(0, &CachedBanner, sizeof(CachedBanner));
    ClearMenuIcon();
    MIi_CpuClear16(0, &SCRATCH->info, 16);
    MIi_CpuClear16(0, BOOT_INFO, 16);
    SCRATCH->info.secureDisable = BOOT_INFO->secureDisable = 0;
    MIi_CpuClear16(0, CARD_HEADER, sizeof(*CARD_HEADER));
    MIi_CpuClear16(0, rawHeader, sizeof(rawHeader));
}

void RemoveMenuSlot1(void)
{
    ResetSlot1Load();
    previewRead = 0;
    bannerAttempts = 0;
    mountedMisses = 0;
    DrawMessage(&BootMenu.tiles[SLOT1].label, &TextLayouts.boot, 45);
    BootMenu.tiles[SLOT1].label.palette = 4;
}

/* Only use the header name as a final fallback for a missing banner title. */
static void DrawFallbackTitle(void)
{
    u16 title[13];
    int i;
    for (i = 0; i < 12 && CARD_HEADER->start[i]; i++) {
        u8 c = CARD_HEADER->start[i];
        title[i] = c >= 32 && c < 127 ? c : '?';
    }
    title[i] = 0;
    DrawMessageText(&BootMenu.tiles[SLOT1].label, title);
}

/* The firmware has already checked the banner CRCs and cleared absent languages.
 * 固件已按版本校验图标与标题，并清空缺失的语言。 */
void ShowMenuCardBanner(void)
{
    u16 title[129];
    struct MessageBox *label = &BootMenu.tiles[SLOT1].label;

    label->entry = GetMessageLayoutEntry(MenuButtons[SLOT1].message);
    if (!CopyCardBanner(&BootMenu.banner) || !BootMenu.banner.version) {
        ClearMenuIcon();
        DrawFallbackTitle();
        return;
    }
    iconDirty = 1;
    CopyMenuCardTitle(title);
    if (title[0])
        DrawMessageText(label, title);
    else
        DrawFallbackTitle();
}

static void CancelCardLoad(void)
{
    /* ARM7 still owns the header until the transfer has stopped. */
    UpdateCardFlags(0, BOOT_CARD_CANCEL);
    ClearMenuIcon();
    DrawMessage(&BootMenu.tiles[SLOT1].label, &TextLayouts.boot, 45);
    BootMenu.tiles[SLOT1].label.palette = 4;
}

void PollMenuSlot1(void)
{
    struct CardHeader *header = (struct CardHeader *)rawHeader;
    struct FrameState *state = GetFrameState();
    int valid;
    u32 chipId;

    slot1Confirmed = 0;
    if (BootMenu.slot1) {
        if ((BOOT_FLAGS & BOOT_LOGO_ERROR) ||
            ((BOOT_FLAGS & BOOT_SLOT1_READY) && SCRATCH->info.secureDisable == 1)) {
            RemoveMenuSlot1();
            return;
        }
        if (BOOT_FLAGS & BOOT_SLOT1_READY) {
            int match = ProbeMenuCard(0, 0);
            if (!match)
                RemoveMenuSlot1();
            else if (match > 0)
                slot1Confirmed = BootMenu.slot1;
        } else if ((BOOT_SHARED->arm7State == WAIT_REQUEST ||
                    BOOT_SHARED->arm7State == UI_STAGED) && !(state->frame % 4)) {
            /* Boot-time UI may show a banner before READY is raised. Check
             * this idle state too, without changing the ready-card path. */
            int match = ProbeMenuCard(0, 0);
            if (!match) {
                if (++mountedMisses >= 2)
                    RemoveMenuSlot1();
            } else if (match > 0) {
                mountedMisses = 0;
            }
        }
        return;
    }
    if (BOOT_FLAGS & BOOT_CARD_INSERTED) {
        u32 flags = BOOT_FLAGS;
        int match;
        if ((flags & BOOT_SLOT1_FAILED) ||
            ((flags & BOOT_CARD_CANCEL) && (flags & BOOT_SLOT1_READY))) {
            RemoveMenuSlot1();
            retryDelay = 12;
            return;
        }
        if (flags & BOOT_CARD_CANCEL)
            return;
        if (state->frame - slot1Started >= 420 || BootMenu.state != BROWSE_MENU) {
            CancelCardLoad();
            return;
        }
        if (!(flags & BOOT_SLOT1_READY) &&
            (!(flags & BOOT_CARD_PREVIEW) || (flags & BOOT_CARD_RESUME)))
            return;
        if (!previewChipId || !(BOOT_FLAGS & BOOT_HAS_SLOT1) ||
            (BOOT_FLAGS & BOOT_LOGO_ERROR) || SCRATCH->info.cardId != previewChipId ||
            !CardHeaderCrcMatches() || previewHeader.headerCrc != CARD_HEADER->headerCrc ||
            previewHeader.bannerOffset != CARD_HEADER->bannerOffset ||
            SCRATCH->info.secureDisable == 1) {
            CancelCardLoad();
            return;
        }
        match = ProbeMenuCard(0, 0);
        if (match < 0)
            return;
        if (!match) {
            CancelCardLoad();
            return;
        }
        if (!(flags & BOOT_SLOT1_READY)) {
            /* Do not publish a partial preview or repeat the read while the bus is busy. */
            if (!previewRead) {
#ifdef MENU_CARD_TRAILER
                ClassifyCardTrailer();
#endif
                CacheCardBanner();
                if (!BannerAvailable && CARD_HEADER->bannerOffset && ++bannerAttempts < 3)
                    return;
                previewRead = 1;
                match = ProbeMenuCard(0, 0);
                if (match < 0)
                    return;
                if (!match) {
                    CancelCardLoad();
                    return;
                }
            }
            ShowMenuCardBanner();
            UpdateCardFlags(0, BOOT_CARD_RESUME);
            return;
        }
        InvalidateDataCacheRange((const void *)CARD_HEADER->arm9.start, CARD_HEADER->arm9.length);
        InvalidateDataCacheRange((const void *)CARD_HEADER->arm7.start, CARD_HEADER->arm7.length);
        UpdateCardFlags(BOOT_CARD_EVENTS, 0);
        BootMenu.slot1 = 1;
        previewChipId = 0;
        return;
    }
    if (retryDelay) {
        retryDelay--;
        return;
    }
    if ((BOOT_FLAGS & BOOT_HAS_SLOT1) || BootMenu.state != BROWSE_MENU ||
        state->frame % 12 || BOOT_SHARED->arm7State != WAIT_REQUEST)
        return;
    valid = ProbeMenuCard(rawHeader, &chipId);
    if (valid < 0)
        return;
    if (!valid || header->logoCrc != 0xcf56 ||
        Arm9SwiGetCrc16(0xffff, header, 0x15e) != header->headerCrc ||
        !MatchesBiosLogo(header->logo))
        return;
    if (!chipId)
        return;
    /* The extend UI has live data starting at 0x02280220. */
    if (header->arm9Offset < 0x4000 || header->arm9Offset > 0x8000 ||
        (header->arm9Offset & 3) || header->arm7Offset < 0x8000 ||
        (header->arm7Offset & 3) ||
        header->arm9.start < 0x02000000 || header->arm9.start >= 0x02280000 ||
        header->arm9Entry < 0x02000000 || header->arm9Entry >= 0x02280000 ||
        ((header->arm7Entry < 0x02000000 || header->arm7Entry >= MAIN_LIMIT) &&
         (header->arm7Entry < 0x037f8000 || header->arm7Entry >= 0x0380f000)) ||
        !header->arm9.length || !header->arm7.length ||
        header->arm9.length > 0x02280000 - header->arm9.start ||
        header->arm7.start + header->arm7.length < header->arm7.start)
        return;
    MIi_CpuCopy32(header, &previewHeader, sizeof(*header));
    previewRead = 0;
    bannerAttempts = 0;
    previewChipId = chipId;
    MIi_CpuCopy32(header, CARD_HEADER, sizeof(*header));
    /* BIOS7 applies this mask after calculating the raw-header CRC. */
    CARD_HEADER->control &= 0x083f1fffUL;
    SCRATCH->info.cardId = chipId;
    SCRATCH->info.cardHeaderCrc = header->headerCrc;
    SCRATCH->info.secureDisable = 0;
    BOOT_SHARED->originalArm7Address = 0;
    ConstrainNdsHeaderImageLoadRanges();
    if (!CARD_HEADER->arm9.length || !CARD_HEADER->arm7.length ||
        (CARD_HEADER->arm7.start < 0x022c0000 &&
         CARD_HEADER->arm7.start + CARD_HEADER->arm7.length > 0x02280000)) {
        RemoveMenuSlot1();
        return;
    }
    if (!SCRATCH->info.hasSerialDebugger)
        CARD_HEADER->control |= 0x00406000;
    PublishBootInfo();
    MI_CpuFill8(SCRATCH->reserved, 0, sizeof(SCRATCH->reserved));
    InvalidateDataCacheRange((const void *)0x02000000, 0x280000);
    InvalidateDataCacheRange((const void *)0x022c0000, 0x40000);
    CleanDataCacheRange(CARD_HEADER, sizeof(*CARD_HEADER));
    CleanDataCacheRange(SCRATCH, sizeof(*SCRATCH));
    slot1Started = state->frame;
    UpdateCardFlags(BOOT_HAS_SLOT1 | BOOT_SLOT1_READY | BOOT_LOGO_ERROR | BOOT_CARD_EVENTS,
                    BOOT_HAS_SLOT1 | BOOT_CARD_INSERTED);
}

int MenuSlot1Confirmed(void)
{
    return slot1Confirmed;
}
#endif
