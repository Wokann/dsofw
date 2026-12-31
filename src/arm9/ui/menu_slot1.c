#ifdef EXTEND_HOTPLUG
#include "arm9/cache.h"
#include "boot_info.h"
#include "boot_transfer.h"
#include "messages.h"
#include "boot_menu.h"
#include "menu_cards.h"
#include "graphics_load.h"
#include "game_patch.h"
#include "nitro/mi.h"
#include "system_frame.h"
#include "text_layouts.h"
extern struct CardBanner CachedBanner;
extern int BannerAvailable;
int ProbeMenuCard(u32 *header, u32 *chipId);
void RetireCardRequests(void);
int ProbeMenuPage(u32 offset, u32 *page);
void ConstrainNdsHeaderImageLoadRanges(void);
void UpdateCardFlags(u32 mask, u32 value);

#if (FW_REGION == INTL && FW_INTL_VERSION == 7) || (FW_REGION == IQUE && FW_IQUE_VERSION == 2) || FW_REGION == KOR
#define MENU_CARD_TRAILER
u32 MenuTrailer[128];
#endif
static u32 rawHeader[128];
/* Only the menu owns this identity until the normal loader takes over.
 * 新卡身份只供菜单使用，不作为程序已装载的凭据。 */
static u32 previewChipId;
static struct CardHeader previewHeader;
static struct MenuCardState slot1;
static unsigned slot1Started, cancelStarted;
static unsigned retryDelay;
static unsigned partialReads, emptyReads;
static int iconDirty;
static int previewRead;
static unsigned bannerAttempts;
enum {
    SETTLE_FRAMES = 6, RETRY_FRAMES = 18, IDLE_FRAMES = 30, PREVIEW_FRAMES = 4,
    BANNER_TRIES = 6, BANNER_LIMIT = 72
};
static unsigned previewFrame;
static unsigned lastIdentityFrame;
static int verifiedThisFrame;
static int recheck;

void RecheckMenuSlot1(void)
{
    BeginCardSample(&slot1);
    retryDelay = SETTLE_FRAMES;
    partialReads = emptyReads = 0;
    recheck = BootMenu.slot1 || (BOOT_FLAGS & BOOT_CARD_INSERTED);
}

/* Compare live ROM with the original banner and preloaded program.
 * 开盖后用卡上实读内容核对图标和已装载程序，不能只看芯片型号。 */
static int SampleMatches(const void *reference, unsigned size)
{
    const u8 *bytes = reference;
    unsigned i;
    for (i = 0; i < size; ++i)
        if (((const u8 *)rawHeader)[i] != bytes[i])
            return 0;
    return 1;
}

static int MatchPage(u32 offset, const void *reference)
{
    int result = ProbeMenuPage(offset, rawHeader);
    return result <= 0 ? result : SampleMatches(reference, sizeof(rawHeader));
}

/* A missing sample is distinct from a failed read. / 无可比数据与读取失败分开处理。 */
enum { MATCH_ID_ONLY = 2 };

struct ProgramSample {
    u32 offset, size;
    const u8 *data;
};

/* A short launcher can still supply part of a normal ROM page.
 * 短程序只比较已装载的有效字节，不读取暂存区外的内存。 */
static int SelectProgramSample(struct ProgramSample *sample)
{
    const struct ImageRange *image = &CARD_HEADER->arm9;
    u32 offset = CARD_HEADER->arm9Offset;
    u32 skip, bytes;
    if (offset >= 0x4000 && offset <= 0x8000 && image->start >= 0x02000000 &&
        image->start < 0x02280000 && image->length <= 0x02280000 - image->start &&
        image->length > 0x8000 - offset) {
        skip = 0x8000 - offset;
        bytes = image->length - skip;
        if (bytes > 512)
            skip += ((bytes - 512) / 2) & ~511u;
        offset += skip;
    } else {
        image = &CARD_HEADER->arm7;
        offset = CARD_HEADER->arm7Offset;
        if (offset < 0x8000 || (offset & 511) || !image->length ||
            image->start < 0x02000000 ||
            (image->start >= 0x02280000 && image->start < 0x022c0000) ||
            image->start >= 0x02300000 ||
            image->length > (image->start < 0x02280000 ? 0x02280000 : 0x02300000) - image->start)
            return 0;
        skip = 0;
    }
    sample->offset = offset;
    bytes = image->length - skip;
    sample->size = bytes < 512 ? bytes : 512;
    sample->data = (const u8 *)(image->start + skip);
    return 1;
}

static int MatchLoadedCard(void)
{
    struct ProgramSample sample;
    int result = MATCH_ID_ONLY;
    if (BannerAvailable && CARD_HEADER->bannerOffset) {
        result = MatchPage(CARD_HEADER->bannerOffset, &CachedBanner);
        if (result <= 0)
            return result;
    }
    if (!SelectProgramSample(&sample))
        return result;
    result = ProbeMenuPage(sample.offset, rawHeader);
    return result <= 0 ? result : SampleMatches(sample.data, sample.size);
}

/* Busy is not a failed sample. Block launch on the first miss.
 * 总线忙不计为失败。首次失配即暂停启动，连续失配才撤卡。 */
static int CheckMenuCard(int ready)
{
    int result = ProbeMenuCard(0, 0);
    if (result > 0 && !ready && previewRead && BannerAvailable &&
        (BOOT_FLAGS & BOOT_CARD_PREVIEW) && GetFrameState()->frame - previewFrame >= PREVIEW_FRAMES)
        result = MatchPage(previewHeader.bannerOffset, &CachedBanner);
    if (result > 0 && ready && recheck) {
        result = MatchLoadedCard();
        if (result > 0) {
            lastIdentityFrame = GetFrameState()->frame;
            verifiedThisFrame = 1;
        }
    }
    if (result < 0)
        return 0;
    if (!result) {
        recheck = 1;
        return CardMissingTwice(&slot1) ? -1 : 0;
    }
    slot1.status = CARD_UNCHECKED;
    if (ready)
        recheck = 0;
    return 1;
}

void SnapshotBackgroundCard(u32 offset, const u8 *data, u32 bytes);
int BackgroundCardChanged(u32 *page, int checkContent);

void BeginBackgroundCards(void)
{
    struct ProgramSample sample;
    if ((BOOT_FLAGS & BOOT_SLOT1_READY) && SelectProgramSample(&sample))
        SnapshotBackgroundCard(sample.offset, sample.data, sample.size);
    else if ((BOOT_FLAGS & BOOT_SLOT1_READY) && BannerAvailable && CARD_HEADER->bannerOffset)
        SnapshotBackgroundCard(CARD_HEADER->bannerOffset, (const u8 *)&CachedBanner, 512);
    else
        SnapshotBackgroundCard(0, 0, 0);
}

/* Never reload the game or touch the network header from an active UI.
 * 子界面只撤销菜单身份，不装载游戏或改写联机卡头。 */
void PollBackgroundSlot1(void)
{
    unsigned frame = GetFrameState()->frame;
    int changed;
    if (!recheck && frame % 30)
        return;
    changed = BackgroundCardChanged(rawHeader, recheck || !(frame % 120));
    if (changed < 0) {
        recheck = 1;
        return;
    }
    recheck = 0;
    if (changed) {
        RetireMenuCard(&slot1);
        RetireCardRequests();
        previewChipId = 0;
        previewRead = 0;
        BannerAvailable = 0;
    }
}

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
    RetireMenuCard(&slot1);
    RetireCardRequests();
    recheck = 0;
    retryDelay = SETTLE_FRAMES;
    partialReads = emptyReads = 0;
    previewRead = 0;
    bannerAttempts = 0;
    DrawMessage(&BootMenu.tiles[SLOT1].label, &TextLayouts.boot, 45);
    BootMenu.tiles[SLOT1].label.palette = 4;
}

/* Only use the header name as a final fallback for a missing banner title. */
static void DrawFallbackTitle(void)
{
    u16 title[13];
    int i, readable = 0;
    for (i = 0; i < 12 && CARD_HEADER->start[i]; i++) {
        u8 c = CARD_HEADER->start[i];
        title[i] = c >= 32 && c < 127 ? c : '?';
        if (c > 32 && c < 127)
            readable = 1;
    }
    if (!readable) {
        title[0] = 'D';
        title[1] = 'S';
        title[2] = ' ';
        title[3] = 'C';
        title[4] = 'a';
        title[5] = 'r';
        title[6] = 'd';
        i = 7;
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
    cancelStarted = GetFrameState()->frame;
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

    BeginCardSample(&slot1);
    verifiedThisFrame = 0;
    if ((BOOT_FLAGS & BOOT_SLOT1_FAILED) && !(BOOT_FLAGS & BOOT_CARD_INSERTED)) {
        RemoveMenuSlot1();
        retryDelay = RETRY_FRAMES;
        return;
    }
    if (BootMenu.slot1) {
        int ready = (BOOT_FLAGS & BOOT_SLOT1_READY) != 0;
        if ((BOOT_FLAGS & BOOT_LOGO_ERROR) ||
            ((BOOT_FLAGS & BOOT_SLOT1_READY) && SCRATCH->info.secureDisable == 1)) {
            RemoveMenuSlot1();
            return;
        }
        /* Identical chips need not contain the same game. / 同型号芯片也可能是不同游戏。 */
        if (ready && state->frame - lastIdentityFrame >= 120)
            recheck = 1;
        if (ready || ((BOOT_SHARED->arm7State == WAIT_REQUEST ||
                       BOOT_SHARED->arm7State == UI_STAGED) && !(state->frame % 4))) {
            int match = CheckMenuCard(ready);
            if (match < 0)
                RemoveMenuSlot1();
            else if (ready && match)
                slot1.status = CARD_CONFIRMED;
        }
        return;
    }
    if (BOOT_FLAGS & BOOT_CARD_INSERTED) {
        u32 flags = BOOT_FLAGS;
        int match;
        if ((flags & BOOT_SLOT1_FAILED) ||
            ((flags & BOOT_CARD_CANCEL) && (flags & BOOT_SLOT1_READY))) {
            RemoveMenuSlot1();
            retryDelay = RETRY_FRAMES;
            return;
        }
        if (flags & BOOT_CARD_CANCEL) {
            /* Recover a lost reply only after ARM7 has relinquished the bus.
             * 取消应答超时，仅在 ARM7 已空闲且总线释放后回收。 */
            if (state->frame - cancelStarted >= 60 &&
                BOOT_SHARED->arm7State == WAIT_REQUEST && !GetLockOwner(CARD_LOCK)) {
                RemoveMenuSlot1();
                retryDelay = RETRY_FRAMES;
            }
            return;
        }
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
        /* Never accept a late completion before the preview handshake.
         * 只有本次预览确认后才接收装载完成通知。 */
        if ((flags & BOOT_SLOT1_READY) &&
            (!(flags & BOOT_CARD_RESUME) || !previewRead)) {
            CancelCardLoad();
            return;
        }
        if (flags & BOOT_SLOT1_READY) {
            if (BOOT_SHARED->arm7State != WAIT_REQUEST)
                return;
            InvalidateDataCacheRange((const void *)CARD_HEADER->arm9.start, CARD_HEADER->arm9.length);
            InvalidateDataCacheRange((const void *)CARD_HEADER->arm7.start, CARD_HEADER->arm7.length);
        }
        /* Leave the bus quiet between banner reads. ARM7 allows 120 frames.
         * 横幅读取间隔内暂停轮询，给 ARM7 的 120 帧超时留出余量。 */
        if (!(flags & BOOT_SLOT1_READY) && !previewRead && bannerAttempts &&
            state->frame - slot1Started < BANNER_LIMIT) {
            unsigned delay = bannerAttempts < 4 ? 3u << (bannerAttempts - 1) : 24;
            if (state->frame - previewFrame < delay)
                return;
        }
        match = CheckMenuCard(flags & BOOT_SLOT1_READY);
        if (match <= 0) {
            if (match < 0)
                CancelCardLoad();
            return;
        }
        if (!(flags & BOOT_SLOT1_READY)) {
            /* Do not publish a partial preview or repeat the read while the bus is busy. */
            if (!previewRead) {
#ifdef MENU_CARD_TRAILER
                if (!bannerAttempts)
                    ClassifyCardTrailer();
#endif
                CacheCardBanner();
                if (!BannerAvailable && CARD_HEADER->bannerOffset && ++bannerAttempts < BANNER_TRIES &&
                    state->frame - slot1Started < BANNER_LIMIT) {
                    previewFrame = state->frame;
                    return;
                }
                previewRead = 1;
                previewFrame = state->frame;
                return;
            }
            /* Confirm in data mode without restarting the card.
             * 以正常数据模式复核，不重复初始化卡带。 */
            if (state->frame - previewFrame < PREVIEW_FRAMES)
                return;
            ShowMenuCardBanner();
            recheck = 1;
            UpdateCardFlags(0, BOOT_CARD_RESUME);
            return;
        }
        UpdateCardFlags(BOOT_CARD_EVENTS, 0);
        BootMenu.slot1 = 1;
        previewChipId = 0;
        return;
    }
    if ((BOOT_FLAGS & BOOT_HAS_SLOT1) || BootMenu.state != BROWSE_MENU ||
        BOOT_SHARED->arm7State != WAIT_REQUEST) {
        retryDelay = SETTLE_FRAMES;
        return;
    }
    if (retryDelay) {
        retryDelay--;
        return;
    }
    /* A timed-out request does not replace the previous sample.
     * 超时不会更新采样，先清除用于判断部分响应的游戏代码。 */
    rawHeader[3] = 0;
    valid = ProbeMenuCard(rawHeader, &chipId);
    if (valid < 0)
        return;
    retryDelay = RETRY_FRAMES;
    if (!valid || !chipId || header->logoCrc != 0xcf56 || !MatchesBiosLogo(header->logo)) {
        /* Back off on partial replies or repeated empty samples.
         * 卡头未就绪或持续空槽时，延长重试间隔。 */
        if (rawHeader[3] && rawHeader[3] != 0xffffffff) {
            emptyReads = 0;
            if (partialReads < 3)
                ++partialReads;
            retryDelay += 10 * partialReads;
        } else {
            partialReads = 0;
            if (emptyReads < 4)
                ++emptyReads;
            if (emptyReads == 4)
                retryDelay = IDLE_FRAMES;
        }
        return;
    }
    partialReads = emptyReads = 0;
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
    previewChipId = chipId;
    previewRead = 0;
    bannerAttempts = 0;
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

int ConfirmSlot1Launch(void)
{
    int match;
    if (BootMenu.state == FADE_TO_GAME && slot1.selected != slot1.generation) {
        CancelMenuCardSelection(SLOT1);
        return 0;
    }
    if (slot1.status != CARD_CONFIRMED)
        return 0;
    if (verifiedThisFrame)
        return 1;
    match = MatchLoadedCard();
    if (!match) {
        recheck = 1;
        slot1.status = CARD_SUSPECT;
    }
    return match > 0;
}

int SelectSlot1Game(void)
{
    return SelectMenuCard(&slot1);
}
#endif
