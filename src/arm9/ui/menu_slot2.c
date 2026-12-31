#if defined(EXTEND_HOTPLUG) || defined(EXTEND_PASSME)
#include "arm9/cache.h"
#include "byte_memory.h"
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
#ifdef EXTEND_PASSME
int SampleSlot2Nds(u16 *crc);
int StageSlot2Nds(int pass, u16 expected);
#endif
void UpdateCardFlags(u32 mask, u32 value);
int SampleSlot2Header(struct GbaHeader *header);
#include "slot2_device.h"
void ReadSlot2Logo(u16 *dst);
int MatchesSlot2Logo(const u16 *logo);
u32 Arm9SwiGetCrc16(u32 seed, const void *data, u32 size);
void StopVibration(void);
int MatchesSlot2Module(u8 mask);

#ifdef EXTEND_PASSME
struct CardBanner Slot2Banner;
static struct {
    int rawNds, dualMode, ndsSelected, direct;
    unsigned hold, ndsSamples;
    u16 ndsCrc;
    unsigned bannerRetries;
} mode;
enum { SLOT2_HOLD_FRAMES = 120, BANNER_RETRIES = 3 };
#ifdef EXTEND_HOTPLUG
void RemoveMenuSlot1(void);
#endif
#endif
static struct MenuCardState slot2;
static int wakeCheck;

#ifdef EXTEND_HOTPLUG
int SelectSlot2Game(void)
{
    return SelectMenuCard(&slot2);
}

#endif

static struct GbaHeader gba;
static u16 menuLogo[110];

static int TryCheckSlot2Logo(void)
{
    int result;
    if (TryLockCartridge(0x6d))
        return -1;
    ReadSlot2Logo(menuLogo);
    result = MatchesSlot2Logo(menuLogo);
    ReleaseCartridge(0x6d);
    return result;
}

/* Defer the whole mount on contention, before publishing the new identity.
 * 特殊设备初始化遇忙时延后挂载，不提前发布身份。 */
static int TryInitMenuDevice(void)
{
    unsigned i;
    if (gba.moduleId || gba.makerCode != 0x3130 || gba.gameCode)
        return 1;
    if (TryLockCartridge(0x6d))
        return 0;
    for (i = 0; i < 16 && Slot2Sample[i] == SLOT2_SAMPLE[i]; ++i) {}
    /* Recheck under the same lock as the configuration writes.
     * 在执行配置写入的同一把锁内复核卡头。 */
    if (!SameSlot2Tail((const volatile struct GbaHeader *)0x08000000, &gba)) {
        ReleaseCartridge(0x6d);
        return 0;
    }
    if (i == 16)
        ConfigureSlot2Device();
    ReleaseCartridge(0x6d);
    return 1;
}

static unsigned slot2Samples;
static u16 lastSlot2Crc;
static int slot2Mounted;
static int unknownSlot2;

static void RemoveSlot2(void)
{
#ifdef EXTEND_HOTPLUG
    int rumble = MatchesSlot2Module(1);
#endif
#ifdef EXTEND_PASSME
    MIi_CpuClear16(0, &mode, sizeof(mode));
    Slot2Banner.version = 0;
#endif
    RetireMenuCard(&slot2);
    unknownSlot2 = 0;
    UpdateCardFlags(BOOT_HAS_SLOT2, 0);
    slot2Mounted = 0;
    slot2Samples = 0;
    BootMenu.slot2 = BootMenu.slot2Present = 0;
    CancelMenuCardSelection(SLOT2);
    MIi_CpuClear16(0, &LaunchWork.gba, sizeof(LaunchWork.gba));
    MIi_CpuClear16(0, BootCartridge(), sizeof(*BootCartridge()));
    BootCartridge()->module.id = 0xffff;
#ifdef EXTEND_HOTPLUG
    if (rumble)
        StopVibration();
#endif
    DrawMessage(&BootMenu.tiles[SLOT2].label, &TextLayouts.boot, 48);
    BootMenu.tiles[SLOT2].label.palette = 4;
}

static int GbaHeaderChecksumMatches(const struct GbaHeader *header)
{
    const u8 *bytes = (const u8 *)header;
    unsigned sum = 0x19;
    unsigned offset;

    /* The complement at 0xbd covers the bytes from the title through 0xbc. */
    for (offset = 0xa0; offset <= 0xbd; offset++)
        sum += bytes[offset];
    return (sum & 0xff) == 0;
}


#ifdef EXTEND_PASSME
/* Both slots use the same CRC chain. Never interpret bytes after an older banner as titles. */
int ValidateMenuBanner(struct CardBanner *banner)
{
    u16 *expected = (u16 *)banner + 1;
    u8 *data = (u8 *)&banner->content;
    u32 crc = 0xffff, size = 0x820;
    int i;
    if (!banner->version)
        return 0;
    for (i = 0; i < BANNER_LANGUAGES - 5; ++i) {
        if (i < banner->version) {
            crc = Arm9SwiGetCrc16(crc, data, size);
            if (crc != expected[i])
                return 0;
        } else {
            MIi_CpuClear16(0, data, size);
        }
        data += size;
        size = sizeof(banner->content.titles[0]);
    }
    return 1;
}

static void DrawSlot2Mode(unsigned retries)
{
    enum { NDS_TITLE = 164 };
    struct MessageBox *label = &BootMenu.tiles[SLOT2].label;
    struct BannerContent *icon = &Slot2Banner.content;
    u16 title[129];

    mode.bannerRetries = 0;
    if (mode.direct && ReadSlot2Banner(&Slot2Banner)) {
        /* Slot-2 owns OBJ tiles 1016..1019 and palette 13. Slot-1 keeps 1020..1023 and 14. */
        CleanDataCacheRange(icon, sizeof(icon->tiles) + sizeof(icon->palette));
        LoadSubObjTiles(icon->tiles, 0x1fc00, sizeof(icon->tiles));
        LoadSubObjPalette(icon->palette, 0x1a0, sizeof(icon->palette));
    #ifdef FW_RESIDENT_ABI
        int lang = BootMenu.language;
        if (!icon->titles[lang][0])
            lang = ENGLISH;
        MIi_CpuCopy16(icon->titles[lang], title, sizeof(icon->titles[0]));
        title[128] = 0;
    #else
        CopyBannerTitle(title, &Slot2Banner);
    #endif
        if (title[0]) {
            label->entry = GetMessageLayoutEntry(MenuButtons[SLOT1].message);
            DrawMessageText(label, title);
            return;
        }
    } else {
        Slot2Banner.version = 0;
        if (mode.direct)
            mode.bannerRetries = retries;
    }
    DrawMessage(label, &TextLayouts.boot, mode.ndsSelected ? NDS_TITLE : 47);
}

int MenuSlot2NdsMode(void)
{
    return mode.ndsSelected;
}

/* One transition per R press. Only a fresh press on this card starts the
 * two-second timer. Releasing R leaves the selected mode in place. */
int UpdateSlot2Mode(int pressed, int held)
{
    if (!held || !BootMenu.slot2 || !slot2Mounted || slot2.status == CARD_SUSPECT) {
        mode.hold = 0;
        return 0;
    }
    /* A busy frame pauses the press. Only a confirmed card can switch. */
    if (pressed)
        mode.hold = 1;
    if (!mode.hold || slot2.status != CARD_CONFIRMED)
        return 0;
    if (!mode.dualMode && mode.hold < SLOT2_HOLD_FRAMES) {
        ++mode.hold;
        return 0;
    }
    mode.direct = 0;
    if (!mode.ndsSelected) {
        int image;
        if (!mode.dualMode) {
            int logo = GbaHeaderChecksumMatches(&gba) ? TryCheckSlot2Logo() : 0;
            if (logo < 0)
                return 0;
            if (!logo) {
                mode.hold = 0;
                return 0;
            }
        }
        image = SampleSlot2Nds(&mode.ndsCrc);
        if (image < 0)
            return 0;
        mode.direct = image;
    }
    mode.hold = 0;
    mode.ndsSelected = !mode.ndsSelected;
    DrawSlot2Mode(BANNER_RETRIES);
    return 1;
}

static int IsPassCard(void)
{
    return !CompareBytes(&gba.gameCode, "PASS", 4) || !CompareBytes(gba.title, "DSBooter", 8);
}
#endif

#ifdef EXTEND_PASSME
static int Slot2LoaderStillPresent(void)
{
    return BootMenu.slot2 && slot2Mounted && mode.ndsSelected &&
           SampleSlot2Header(&gba) == 1 &&
           Arm9SwiGetCrc16(0xffff, &gba, sizeof(gba)) == lastSlot2Crc &&
           gba.fixed == 0x96 && GbaHeaderChecksumMatches(&gba) &&
           (!mode.dualMode || IsPassCard()) && TryCheckSlot2Logo() == 1;
}

int LoadMenuSlot2Nds(void)
{
    int staged;
    if (
#ifdef EXTEND_HOTPLUG
        (BOOT_FLAGS & BOOT_CARD_INSERTED) ||
#endif
        (BOOT_SHARED->arm7State != WAIT_REQUEST && BOOT_SHARED->arm7State != UI_STAGED)) {
        CancelMenuCardSelection(SLOT2);
        mode.hold = 0;
        return 0;
    }
    if (!mode.rawNds && !Slot2LoaderStillPresent()) {
        RemoveSlot2();
        return 0;
    }
    staged = StageSlot2Nds(!mode.direct, mode.direct ? mode.ndsCrc : lastSlot2Crc);
    if (staged < 0) {
        /* The two slots use the same program RAM. Discard a partial load. */
#ifdef EXTEND_HOTPLUG
        RemoveMenuSlot1();
#else
        UpdateCardFlags(BOOT_HAS_SLOT1 | BOOT_SLOT1_READY, 0);
        BootMenu.slot1 = 0;
#endif
    }
    if (staged <= 0) {
        RemoveSlot2();
        return 0;
    }
    /* Only raw images have replaced the staged Slot-1 program. */
#ifdef EXTEND_HOTPLUG
    UpdateCardFlags(mode.direct ? BOOT_SLOT1_READY | BOOT_CARD_EVENTS : 0, BOOT_SLOT2_NDS);
#else
    UpdateCardFlags(mode.direct ? BOOT_SLOT1_READY : 0, BOOT_SLOT2_NDS);
#endif
    return 1;
}
#endif

#ifdef EXTEND_HOTPLUG
int ConfirmSlot2Launch(void)
{
    if (slot2.selected != slot2.generation) {
        CancelMenuCardSelection(SLOT2);
        return 0;
    }
    /* Keep the retail GBA logo decision. NDS mode validates its loader separately.
     * GBA 沿用原版标志判定，NDS 模式另行检查引导程序。 */
    return slot2.status == CARD_CONFIRMED && !(BOOT_FLAGS & BOOT_CARD_INSERTED) &&
           BOOT_SHARED->arm7State == WAIT_REQUEST;
}

#endif

static void PublishSlot2Identity(int game)
{
    struct Slot2Identity *cart = BootCartridge();
    unsigned i;
    cart->removed = 1;
    MIi_CpuCopy16(&gba, &LaunchWork.gba, sizeof(gba));
    cart->module.id = gba.moduleId;
    for (i = 0; i < 3; ++i)
        cart->info[i] = gba.info[i];
    cart->makerCode = gba.makerCode;
    cart->gameCode = gba.gameCode;
    cart->checkGameCode = game;
    cart->removed = 0;
}

#ifdef EXTEND_HOTPLUG
void RecheckMenuSlot2(void)
{
    BeginCardSample(&slot2);
    wakeCheck = 1;
}

/* Track accessories independently of menu graphics and launch flags.
 * 子界面只更新外设，不改菜单图层和启动标记。 */
void PollBackgroundSlot2(void)
{
    static unsigned samples;
    static int previous;
    static u16 fingerprint;
    struct Slot2Identity *cart = BootCartridge();
    int sample;
    u16 crc;

    if (!wakeCheck && GetFrameState()->frame % 8)
        return;
    sample = SampleSlot2Header(&gba);
    if (sample < 0)
        return;
    if (wakeCheck)
        samples = 0;
    wakeCheck = 0;
    crc = sample == 1 ? Arm9SwiGetCrc16(0xffff, &gba, sizeof(gba)) : 0;
    if (!samples || sample != previous || crc != fingerprint) {
        previous = sample;
        fingerprint = crc;
        samples = 1;
        return;
    }
    if (samples == 2)
        return;
    samples = 2;
    if (sample == 1 && !cart->removed && cart->module.id == gba.moduleId &&
        SameSlot2Tail(&gba, &LaunchWork.gba))
        return;
    RetireMenuCard(&slot2);
    cart->removed = 1;
    if (MatchesSlot2Module(1))
        StopVibration();
    if (sample != 1 || gba.fixed == 0x96 || !gba.moduleId || gba.moduleId == 0xffff)
        return;
    PublishSlot2Identity(0);
}

#endif

static void ConfirmSlot2(void)
{
    slot2.status = CARD_CONFIRMED;
#ifdef EXTEND_PASSME
    if (mode.bannerRetries)
        DrawSlot2Mode(mode.bannerRetries - 1);
#endif
}

void PollMenuSlot2(void)
{
    struct Slot2Identity *cart = BootCartridge();
    u16 crc;
    int game, unknown, sample;

    BeginCardSample(&slot2);
    if (!BootMenu.slot2 && !wakeCheck && slot2.status != CARD_SUSPECT &&
        GetFrameState()->frame % 4)
        return;
#ifdef EXTEND_HOTPLUG
    /* Remount in the menu. / 只在主菜单清空卡槽并重新识别。 */
    if (wakeCheck)
        RemoveSlot2();
#endif
    wakeCheck = 0;
    sample = SampleSlot2Header(&gba);
    if (sample < 0)
        return;
#ifdef EXTEND_PASSME
    /* A GBA logo occupies the DS program fields. The fixed byte and checksum
     * alone can also occur in a valid DS image. */
    if (mode.rawNds || (!BootMenu.slot2 &&
        (sample != 1 || !MatchesBiosLogo((const u16 *)gba.logo)))) {
        int raw = SampleSlot2Nds(&crc);
        if (raw < 0)
            return;
        if (raw) {
            if (mode.rawNds && crc == mode.ndsCrc) {
                ConfirmSlot2();
                return;
            }
            if (mode.rawNds || BootMenu.slot2Present) {
                if (CardMissingTwice(&slot2))
                    RemoveSlot2();
                return;
            }
            slot2Samples = 0;
            if (crc != mode.ndsCrc)
                mode.ndsSamples = 0;
            mode.ndsCrc = crc;
            if (++mode.ndsSamples == 3) {
                mode.rawNds = mode.direct = mode.ndsSelected = 1;
                BootMenu.slot2 = BootMenu.slot2Present = 1;
                DrawSlot2Mode(BANNER_RETRIES);
            }
            return;
        }
        mode.ndsSamples = 0;
        if (mode.rawNds) {
            if (CardMissingTwice(&slot2))
                RemoveSlot2();
            return;
        }
    }
#endif
    unknown = sample == 2;
    crc = sample ? Arm9SwiGetCrc16(0xffff, &gba, sizeof(gba)) : 0;
    if (BootMenu.slot2 || BootMenu.slot2Present) {
        int same = unknown ? unknownSlot2 :
            !unknownSlot2 && sample && gba.moduleId == cart->module.id &&
            SameSlot2Tail(&gba, &LaunchWork.gba);
        if (sample && same && (!slot2Mounted || lastSlot2Crc == crc)) {
            if (!unknown)
                cart->removed = 0;
#ifdef EXTEND_PASSME
            if (!slot2Mounted && BootMenu.slot2 && IsPassCard() && GbaHeaderChecksumMatches(&gba)) {
                int logo = TryCheckSlot2Logo();
                if (logo < 0)
                    return;
                mode.dualMode = logo;
            }
#endif
            slot2Mounted = 1;
            lastSlot2Crc = crc;
            if (BootMenu.slot2)
                ConfirmSlot2();
            else
                slot2.status = CARD_UNCHECKED;
            return;
        }
        /* Suspend device writes on the first mismatch. / 首次失配即暂停设备写入。 */
        cart->removed = 1;
        if (CardMissingTwice(&slot2))
            RemoveSlot2();
        return;
    }
    if (!sample) {
        slot2Samples = 0;
        return;
    }
    if (crc != lastSlot2Crc || unknownSlot2 != unknown)
        slot2Samples = 0;
    unknownSlot2 = unknown;
    lastSlot2Crc = crc;
    if (++slot2Samples < 3)
        return;
    slot2Samples = 0;
    if (unknown) {
        cart->removed = 1;
        BootMenu.slot2Present = 1;
        DrawMessage(&BootMenu.tiles[SLOT2].label, &TextLayouts.boot, 49);
        return;
    }
    /* Only a verified GBA game can be launched. Other present modules use
     * the same non-selectable message as the initial menu. */
    game = gba.fixed == 0x96 ? TryCheckSlot2Logo() : 0;
    if (game < 0)
        return;
    /* A valid game header with a failed logo read needs another sample.
     * 卡头校验通过但没有读到标志时，先重试，避免误判为外设。 */
    if ((!game && gba.fixed == 0x96 && GbaHeaderChecksumMatches(&gba)) ||
        (!game && gba.moduleId == 0xffff) || SampleSlot2Header(&gba) != 1 ||
        crc != Arm9SwiGetCrc16(0xffff, &gba, sizeof(gba)))
        return;

    if (game && !TryInitMenuDevice())
        return;
    PublishSlot2Identity(game);
    UpdateCardFlags(BOOT_HAS_SLOT2, game ? BOOT_HAS_SLOT2 : 0);
    slot2Mounted = 1;
#ifdef EXTEND_PASSME
    mode.dualMode = game && IsPassCard() && GbaHeaderChecksumMatches(&gba);
#endif
    BootMenu.slot2 = game;
    BootMenu.slot2Present = 1;
    DrawMessage(&BootMenu.tiles[SLOT2].label, &TextLayouts.boot, game ? 47 : 49);
}

#endif
