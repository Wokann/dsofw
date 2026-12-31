#ifdef EXTEND_HOTPLUG
#include "arm9/cache.h"
#include "byte_memory.h"
#include "boot_info.h"
#include "boot_transfer.h"
#include "messages.h"
#include "boot_menu.h"
#include "menu_cards.h"
#include "menu_card_io.h"
#include "graphics_load.h"
#include "game_patch.h"
#include "nitro/mi.h"
#include "system_frame.h"
#include "text_layouts.h"
extern struct CardBanner CachedBanner;
extern int BannerAvailable;
int ProbeMenuCard(u32 *header, u32 *chipId, int allowLegacy);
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
static int menuLoadConflict;
static struct MenuCardState slot1;
static unsigned cancelStarted;
static unsigned verifyWait;
static unsigned bannerAttempts, bannerFrame;
static unsigned retryDelay;
static unsigned partialReads, emptyReads;
static int legacySeen;
static int iconDirty;
enum { SETTLE_FRAMES = 6, RETRY_FRAMES = 18, IDLE_FRAMES = 30 };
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

/* A cached banner cannot identify the card currently in the slot.
 * 预读区的横幅仅用于显示，换卡复核只比较能从卡上重读的数据。 */
static int LiveBanner(void)
{
    return BannerAvailable && CARD_HEADER->bannerOffset >= 0x8000;
}

static int MatchPage(u32 offset, const void *reference, unsigned size)
{
    int result = ProbeMenuPage(offset, rawHeader);
    return result <= 0 ? result : !CompareBytes(rawHeader, reference, size);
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
    u32 skip = offset < 0x8000 ? 0x8000 - offset : 0;
    u32 bytes;
    if (image->start >= 0x02000000 &&
        image->start < 0x02280000 && image->length <= 0x02280000 - image->start &&
        image->length > skip) {
        bytes = image->length - skip;
        if (bytes > 512)
            skip += ((bytes - 512) / 2) & ~511u;
        offset += skip;
    } else {
        image = &CARD_HEADER->arm7;
        offset = CARD_HEADER->arm7Offset;
        if (offset < 0x8000 || !image->length ||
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
    if (LiveBanner()) {
        result = MatchPage(CARD_HEADER->bannerOffset, &CachedBanner, sizeof(rawHeader));
        if (result <= 0)
            return result;
    }
    if (!SelectProgramSample(&sample))
        return result;
    return MatchPage(sample.offset, sample.data, sample.size);
}

/* Busy is not a failed sample. Block launch on the first miss.
 * 总线忙不计为失败。首次失配即暂停启动，连续失配才撤卡。 */
static int CheckMenuCard(int ready)
{
    int result = ProbeMenuCard(0, 0, 0);
    if (result > 0 && ready && recheck) {
        result = MatchLoadedCard();
        /* After a gap, an ID alone cannot confirm the previous card.
         * 读卡中断后，若只有 ID 可比，重新识别而不沿用旧卡。 */
        if (result == MATCH_ID_ONLY &&
            (slot1.status == CARD_SUSPECT || !SCRATCH->info.cardId || SCRATCH->info.cardId == 0xffffffff))
            result = 0;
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
    BeginMenuCards();
    if ((BOOT_FLAGS & BOOT_SLOT1_READY) && SelectProgramSample(&sample))
        SnapshotBackgroundCard(sample.offset, sample.data, sample.size);
    else if ((BOOT_FLAGS & BOOT_SLOT1_READY) && LiveBanner())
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
    BootMenu.legacy = legacySeen = 0;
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
    DrawMessage(&BootMenu.tiles[SLOT1].label, &TextLayouts.boot, 45);
    BootMenu.tiles[SLOT1].label.palette = 4;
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
        iconDirty = 1;
        CopyMenuCardTitle(title);
        /* A valid banner owns the title even when its text is empty.
         * 有效横幅即使标题为空也原样显示。 */
        DrawMessageText(label, title);
        return;
    }
    ClearMenuIcon();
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
    if (BootMenu.slot1 && !BootMenu.legacy) {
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
        if (BootMenu.state != BROWSE_MENU) {
            CancelCardLoad();
            return;
        }
        if (!(flags & BOOT_SLOT1_READY) &&
            (!(flags & BOOT_CARD_PREVIEW) || (flags & BOOT_CARD_RESUME)))
            return;
        if (!(BOOT_FLAGS & BOOT_HAS_SLOT1) ||
            (BOOT_FLAGS & BOOT_LOGO_ERROR) || SCRATCH->info.cardId != previewChipId ||
            !CardHeaderCrcMatches() || previewHeader.headerCrc != CARD_HEADER->headerCrc ||
            previewHeader.bannerOffset != CARD_HEADER->bannerOffset ||
            SCRATCH->info.secureDisable == 1) {
            CancelCardLoad();
            return;
        }
        /* Follow the boot order without interleaving extra card commands.
         * 按开机顺序读取尾部和横幅，期间不插入额外读卡命令。 */
        if (!(flags & BOOT_SLOT1_READY)) {
            if (bannerAttempts) {
                unsigned delay = bannerAttempts < 4 ? 3u << (bannerAttempts - 1) : 24;
                if (state->frame - bannerFrame < delay)
                    return;
            }
#ifdef MENU_CARD_TRAILER
            if (!bannerAttempts)
                ClassifyCardTrailer();
#endif
            CacheCardBanner();
            if (!BannerAvailable && CARD_HEADER->bannerOffset && ++bannerAttempts < 6) {
                bannerFrame = state->frame;
                return;
            }
            ShowMenuCardBanner();
            recheck = 1;
            verifyWait = 0;
            UpdateCardFlags(0, BOOT_CARD_RESUME);
            return;
        }
        if (!(flags & BOOT_CARD_RESUME)) {
            CancelCardLoad();
            return;
        }
        if (BOOT_SHARED->arm7State != WAIT_REQUEST)
            return;
        if (CARD_HEADER->arm9.length)
            InvalidateDataCacheRange((const void *)CARD_HEADER->arm9.start, CARD_HEADER->arm9.length);
        if (CARD_HEADER->arm7.length)
            InvalidateDataCacheRange((const void *)CARD_HEADER->arm7.start, CARD_HEADER->arm7.length);
        match = CheckMenuCard(1);
        if (match <= 0) {
            if (match < 0 || ++verifyWait >= 120)
                CancelCardLoad();
            return;
        }
        /* The old menu rejected ARM7 offsets below 0x8000. Keep even blank
         * labels for cards it accepted. Only label a newly loaded unnamed card. */
        if (previewHeader.arm7Offset < 0x8000 && (previewHeader.start[0x1f] & 4) &&
            !BootMenu.banner.version && !previewHeader.start[0]) {
            static u16 autoTitle[] = { 'A','u','t','o',' ','S','t','a','r','t',0 };
            DrawMessageText(&BootMenu.tiles[SLOT1].label, autoTitle);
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
    /* Count only actual empty replies. An incomplete read takes the partial-reply path.
     * 读取不完整时走部分响应的重试分支，不计为空卡头。 */
    valid = ProbeMenuCard(rawHeader, &chipId, emptyReads != 0);
    if (valid < 0)
        return;
    retryDelay = RETRY_FRAMES;
    /* A signature is only a menu entry. Never mark a program as loaded.
     * 两次应答后才显示，程序装载标志仍由启动流程设置。 */
    if (valid == PROBE_LEGACY) {
        if (legacySeen && !BootMenu.legacy) {
            static u16 name[] = { 'L','e','g','a','c','y',' ','S','l','o','t','-','1',0 };
            struct MessageBox *label = &BootMenu.tiles[SLOT1].label;
            BootMenu.legacy = BootMenu.slot1 = 1;
            ClearMenuIcon();
            label->entry = GetMessageLayoutEntry(MenuButtons[SLOT1].message);
            DrawMessageText(label, name);
        }
        legacySeen = 1;
        slot1.status = CARD_UNCHECKED;
        return;
    }
    legacySeen = 0;
    if (BootMenu.legacy) {
        if (CardMissingTwice(&slot1))
            RemoveMenuSlot1();
        return;
    }
    if (valid != PROBE_CARD || header->logoCrc != 0xcf56 || !MatchesBiosLogo(header->logo)) {
        /* Back off on partial replies or repeated empty samples.
         * 卡头未就绪或持续空槽时，延长重试间隔。 */
        if (valid != PROBE_EMPTY) {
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
    MIi_CpuCopy32(header, &previewHeader, sizeof(*header));
    previewChipId = chipId;
    bannerAttempts = 0;
    MIi_CpuCopy32(header, CARD_HEADER, sizeof(*header));
    /* BIOS7 applies this mask after calculating the raw-header CRC. */
    CARD_HEADER->control &= 0x083f1fffUL;
    SCRATCH->info.cardId = chipId;
    SCRATCH->info.cardHeaderCrc = header->headerCrc;
    SCRATCH->info.secureDisable = 0;
    BOOT_SHARED->originalArm7Address = 0;
    /* Saturate wrapped ends before applying the retail memory limits.
     * 先防止长度加法回绕，冷启动的范围裁剪函数保持原样。 */
    if (CARD_HEADER->arm9.length > ~CARD_HEADER->arm9.start)
        CARD_HEADER->arm9.length = ~CARD_HEADER->arm9.start;
    if (CARD_HEADER->arm7.length > ~CARD_HEADER->arm7.start)
        CARD_HEADER->arm7.length = ~CARD_HEADER->arm7.start;
    ConstrainNdsHeaderImageLoadRanges();
    menuLoadConflict = 0;
#if FW_REGION == INTL
    /* The original international loader allows ARM9 up to 0x022c0000.
     * 国际版冷启动的上界更高，菜单运行时仍需避开界面。 */
    if (CARD_HEADER->arm9.length && CARD_HEADER->arm9.start >= 0x02280000) {
        menuLoadConflict = 1;
        CARD_HEADER->arm9.length = 0;
    } else if (CARD_HEADER->arm9.length > 0x02280000 - CARD_HEADER->arm9.start)
        CARD_HEADER->arm9.length = 0x02280000 - CARD_HEADER->arm9.start;
#endif
    /* Reset restores staged data after clearing the menu, then clears staging.
     * 复位时先清菜单再还原暂存内容，最后清暂存区。 */
    if (CARD_HEADER->arm7.length && CARD_HEADER->arm7.start < 0x022c0000 &&
        CARD_HEADER->arm7.start + CARD_HEADER->arm7.length > 0x02280000) {
        if (CARD_HEADER->arm7.length > 0x40000 ||
            CARD_HEADER->arm7.start + CARD_HEADER->arm7.length > 0x022c0000) {
            menuLoadConflict = 1;
            CARD_HEADER->arm7.length = 0;
        } else {
            BOOT_SHARED->originalArm7Address = CARD_HEADER->arm7.start;
            CARD_HEADER->arm7.start = 0x022c0000;
        }
    }
    if (!SCRATCH->info.hasSerialDebugger)
        CARD_HEADER->control |= 0x00406000;
    PublishBootInfo();
    MI_CpuFill8(SCRATCH->reserved, 0, sizeof(SCRATCH->reserved));
    InvalidateDataCacheRange((const void *)0x02000000, 0x280000);
    InvalidateDataCacheRange((const void *)0x022c0000, 0x40000);
    CleanDataCacheRange(CARD_HEADER, sizeof(*CARD_HEADER));
    CleanDataCacheRange(SCRATCH, sizeof(*SCRATCH));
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
    /* A zero-length segment is skipped, not a failed menu relocation.
     * 原版跳过空段，只有菜单无法暂存的情况才算装载冲突。 */
    if (menuLoadConflict ||
        CARD_HEADER->arm9Entry < 0x02000000 || CARD_HEADER->arm9Entry >= 0x02280000 ||
        ((CARD_HEADER->arm7Entry < 0x02000000 || CARD_HEADER->arm7Entry >= MAIN_LIMIT) &&
         (CARD_HEADER->arm7Entry < 0x037f8000 || CARD_HEADER->arm7Entry >= 0x0380f000)))
        return 0;
    return SelectMenuCard(&slot1);
}
#endif
