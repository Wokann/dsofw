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
#ifdef FW_RESIDENT_ABI
u32 MenuTrailer[128];
#endif
#endif

/* Keep the original probe for comparison while the loader updates CARD_HEADER.
 * 菜单保留首次读到的卡头，供装载程序更新 CARD_HEADER 后比对。 */
static union {
    u32 words[128];
    struct CardHeader header;
} preview;
static struct {
    u32 previewChipId;
    int confirmed;
    unsigned started;
    unsigned retryDelay;
    int iconDirty;
    int previewRead;
    unsigned bannerAttempts;
    unsigned mountedMisses;
} slot1;

void UploadPendingMenuIcon(void)
{
    const struct BannerContent *icon = &BootMenu.banner.content;
    if (!slot1.iconDirty)
        return;
    slot1.iconDirty = 0;
    CleanDataCacheRange(icon, sizeof(icon->tiles) + sizeof(icon->palette));
    LoadSubObjTiles(icon->tiles, 0x1fe00, sizeof(icon->tiles));
    LoadSubObjPalette(icon->palette, 0x1c0, sizeof(icon->palette));
}

static void ClearMenuIcon(void)
{
    MIi_CpuClear16(0, &BootMenu.banner, sizeof(BootMenu.banner));
    slot1.iconDirty = 1;
}

static void DrawEmptySlot1(void)
{
    DrawMessage(&BootMenu.tiles[SLOT1].label, &TextLayouts.boot, 45);
    BootMenu.tiles[SLOT1].label.palette = 4;
}

/* A header is not a loaded game. Drop the launch flags before replacing it.
 * 新卡头不代表程序已装载。先撤销旧卡的启动状态。 */
void RemoveMenuSlot1(void)
{
    struct FrameState *state = GetFrameState();
    UpdateCardFlags(BOOT_HAS_SLOT1 | BOOT_SLOT1_READY | BOOT_LOGO_ERROR | BOOT_CARD_EVENTS, 0);
    state->autoSlot1 = state->forceSlot1 = 0;
    BootMenu.slot1 = 0;
    slot1.previewChipId = 0;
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
    MIi_CpuClear16(0, &preview, sizeof(preview));
    slot1.previewRead = 0;
    slot1.bannerAttempts = 0;
    slot1.mountedMisses = 0;
    DrawEmptySlot1();
}

/* The firmware has already checked the banner CRCs and cleared absent languages.
 * 固件已按版本校验图标与标题，并清空缺失的语言。 */
void ShowMenuCardBanner(void)
{
    u16 title[129];
    int i;
    struct MessageBox *label = &BootMenu.tiles[SLOT1].label;

    label->entry = GetMessageLayoutEntry(MenuButtons[SLOT1].message);
    if (CopyCardBanner(&BootMenu.banner) && BootMenu.banner.version) {
        slot1.iconDirty = 1;
        CopyMenuCardTitle(title);
        if (title[0]) {
            DrawMessageText(label, title);
            return;
        }
    } else {
        ClearMenuIcon();
    }
    /* Fall back to the header name only after checking the banner.
     * 仅在横幅没有标题时回退到卡头名称。 */
    for (i = 0; i < 12 && CARD_HEADER->start[i]; i++) {
        u8 c = CARD_HEADER->start[i];
        title[i] = c >= 32 && c < 127 ? c : '?';
    }
    title[i] = 0;
    DrawMessageText(label, title);
}

static void CancelCardLoad(void)
{
    /* ARM7 still owns the header until the transfer has stopped. */
    UpdateCardFlags(0, BOOT_CARD_CANCEL);
    ClearMenuIcon();
    DrawEmptySlot1();
}

/* A busy bus leaves the request pending. Only a confirmed miss cancels it.
 * 总线忙时保留请求，确认拔卡后才取消。 */
static int PreviewCardPresent(void)
{
    int match = ProbeMenuCard(0, 0);
    if (!match)
        CancelCardLoad();
    return match > 0;
}

void PollMenuSlot1(void)
{
    const struct CardHeader *header = &preview.header;
    struct FrameState *state = GetFrameState();
    int valid;
    u32 chipId;

    slot1.confirmed = 0;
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
                slot1.confirmed = BootMenu.slot1;
        } else if ((BOOT_SHARED->arm7State == WAIT_REQUEST ||
                    BOOT_SHARED->arm7State == UI_STAGED) && !(state->frame % 4)) {
            /* Boot-time UI may show a banner before READY is raised. Check
             * this idle state too, without changing the ready-card path. */
            int match = ProbeMenuCard(0, 0);
            if (!match) {
                if (++slot1.mountedMisses >= 2)
                    RemoveMenuSlot1();
            } else if (match > 0) {
                slot1.mountedMisses = 0;
            }
        }
        return;
    }
    if (BOOT_FLAGS & BOOT_CARD_INSERTED) {
        u32 flags = BOOT_FLAGS;
        if ((flags & BOOT_SLOT1_FAILED) ||
            ((flags & BOOT_CARD_CANCEL) && (flags & BOOT_SLOT1_READY))) {
            RemoveMenuSlot1();
            slot1.retryDelay = 12;
            return;
        }
        if (flags & BOOT_CARD_CANCEL)
            return;
        if (state->frame - slot1.started >= 420 || BootMenu.state != BROWSE_MENU) {
            CancelCardLoad();
            return;
        }
        if (!(flags & BOOT_SLOT1_READY) &&
            (!(flags & BOOT_CARD_PREVIEW) || (flags & BOOT_CARD_RESUME)))
            return;
        if (!slot1.previewChipId || !(BOOT_FLAGS & BOOT_HAS_SLOT1) ||
            (BOOT_FLAGS & BOOT_LOGO_ERROR) || SCRATCH->info.cardId != slot1.previewChipId ||
            !CardHeaderCrcMatches() || header->headerCrc != CARD_HEADER->headerCrc ||
            header->bannerOffset != CARD_HEADER->bannerOffset ||
            SCRATCH->info.secureDisable == 1) {
            CancelCardLoad();
            return;
        }
        if (!PreviewCardPresent())
            return;
        if (!(flags & BOOT_SLOT1_READY)) {
            /* Do not publish a partial preview or repeat the read while the bus is busy. */
            if (!slot1.previewRead) {
#ifdef MENU_CARD_TRAILER
                ClassifyCardTrailer();
#endif
                CacheCardBanner();
                if (!BannerAvailable && CARD_HEADER->bannerOffset && ++slot1.bannerAttempts < 3)
                    return;
                slot1.previewRead = 1;
                if (!PreviewCardPresent())
                    return;
            }
            ShowMenuCardBanner();
            UpdateCardFlags(0, BOOT_CARD_RESUME);
            return;
        }
        InvalidateDataCacheRange((const void *)CARD_HEADER->arm9.start, CARD_HEADER->arm9.length);
        InvalidateDataCacheRange((const void *)CARD_HEADER->arm7.start, CARD_HEADER->arm7.length);
        UpdateCardFlags(BOOT_CARD_EVENTS, 0);
        BootMenu.slot1 = 1;
        slot1.previewChipId = 0;
        return;
    }
    if (slot1.retryDelay) {
        slot1.retryDelay--;
        return;
    }
    if ((BOOT_FLAGS & BOOT_HAS_SLOT1) || BootMenu.state != BROWSE_MENU ||
        state->frame % 12 || BOOT_SHARED->arm7State != WAIT_REQUEST)
        return;
    valid = ProbeMenuCard(preview.words, &chipId);
    if (valid <= 0 || header->logoCrc != 0xcf56 ||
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
    slot1.previewRead = 0;
    slot1.bannerAttempts = 0;
    slot1.previewChipId = chipId;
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
    slot1.started = state->frame;
    UpdateCardFlags(BOOT_HAS_SLOT1 | BOOT_SLOT1_READY | BOOT_LOGO_ERROR | BOOT_CARD_EVENTS,
                    BOOT_HAS_SLOT1 | BOOT_CARD_INSERTED);
}

int MenuSlot1Confirmed(void)
{
    return slot1.confirmed;
}
#endif
