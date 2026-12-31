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
void UpdateCardFlags(u32 mask, u32 value);
int SampleSlot2Header(struct GbaHeader *header);
#include "slot2_device.h"
void ReadSlot2Logo(u16 *dst);
int MatchesSlot2Logo(const u16 *logo);
u32 Arm9SwiGetCrc16(u32 seed, const void *data, u32 size);
void StopVibration(void);
int MatchesSlot2Module(u8 mask);

static struct MenuCardState slot2;
static int wakeCheck;

int SelectSlot2Game(void)
{
    return SelectMenuCard(&slot2);
}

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
    int rumble = MatchesSlot2Module(1);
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
    if (rumble)
        StopVibration();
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


/* Cold boot saved only the last 64 bytes. Check them just before GBA mode.
 * 冷启动只保留卡头末尾 64 字节，进入 GBA 模式前重新核对。 */
int ConfirmDirectSlot2(void)
{
    int sample;
    /* Only the original A+B+L+X+Y shortcut can request a nonstandard cart.
     * 普通自动启动要求有效 GBA 卡，原版组合键入口单独保留。 */
    if (BOOT_FLAGS & BOOT_HAS_SLOT2) {
        int logo = TryCheckSlot2Logo();
        if (logo <= 0)
            return logo;
    } else if (!GetFrameState()->bootSlot2 || !GetFrameState()->allowShortcut) {
        return 0;
    }
    sample = SampleSlot2Header(&gba);
    if (sample <= 0)
        return sample;
    if ((BOOT_FLAGS & BOOT_HAS_SLOT2) &&
        (sample != 1 || gba.fixed != 0x96 || !GbaHeaderChecksumMatches(&gba)))
        return 0;
    return SameSlot2Tail(&gba, &LaunchWork.gba);
}

int ConfirmSlot2Launch(void)
{
    if (slot2.selected != slot2.generation) {
        CancelMenuCardSelection(SLOT2);
        return 0;
    }
    if (slot2.status != CARD_CONFIRMED || (BOOT_FLAGS & BOOT_CARD_INSERTED) ||
        BOOT_SHARED->arm7State != WAIT_REQUEST)
        return 0;
    if (!GbaHeaderChecksumMatches(&gba)) {
        RemoveSlot2();
        return 0;
    }
    return 1;
}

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

void RecheckMenuSlot2(void)
{
    BeginCardSample(&slot2);
    slot2Samples = 0;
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

void PollMenuSlot2(void)
{
    struct Slot2Identity *cart = BootCartridge();
    u16 crc;
    int game, unknown, sample;

    BeginCardSample(&slot2);
    if (!BootMenu.slot2 && !wakeCheck && slot2.status != CARD_SUSPECT &&
        GetFrameState()->frame % 4)
        return;
    sample = SampleSlot2Header(&gba);
    if (sample < 0)
        return;
    wakeCheck = 0;
    unknown = sample == 2;
    crc = sample ? Arm9SwiGetCrc16(0xffff, &gba, sizeof(gba)) : 0;
    if (BootMenu.slot2 || BootMenu.slot2Present) {
        int same = unknown ? unknownSlot2 :
            !unknownSlot2 && sample && gba.moduleId == cart->module.id &&
            SameSlot2Tail(&gba, &LaunchWork.gba);
        if (sample && same && (!slot2Mounted || lastSlot2Crc == crc)) {
            if (!unknown)
                cart->removed = 0;
            slot2Mounted = 1;
            lastSlot2Crc = crc;
            slot2.status = BootMenu.slot2 ? CARD_CONFIRMED : CARD_UNCHECKED;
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
    if ((game && !GbaHeaderChecksumMatches(&gba)) ||
        (!game && gba.moduleId == 0xffff) || SampleSlot2Header(&gba) != 1 ||
        crc != Arm9SwiGetCrc16(0xffff, &gba, sizeof(gba)))
        return;

    if (game && !TryInitMenuDevice())
        return;
    PublishSlot2Identity(game);
    UpdateCardFlags(BOOT_HAS_SLOT2, game ? BOOT_HAS_SLOT2 : 0);
    slot2Mounted = 1;
    BootMenu.slot2 = game;
    BootMenu.slot2Present = 1;
    DrawMessage(&BootMenu.tiles[SLOT2].label, &TextLayouts.boot, game ? 47 : 49);
}

#endif
