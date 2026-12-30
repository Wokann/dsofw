#if defined(EXTEND_HOTPLUG) || defined(EXTEND_PASSME)
#include "byte_memory.h"
#include "boot_info.h"
#include "boot_transfer.h"
#include "messages.h"
#include "boot_menu.h"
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
void ReadSlot2Bytes(u32 offset, void *buffer, u32 bytes);
void InitSlot2Device(void);
int CheckSlot2Logo(void);
int WasSlot2Removed(void);
u32 Arm9SwiGetCrc16(u32 seed, const void *data, u32 size);
void CancelMenuCardSelection(int slot);
#ifdef EXTEND_HOTPLUG
void RemoveMenuSlot1(void);
#endif

static struct GbaHeader gba;
static struct {
    unsigned samples;
    u16 crc;
    int mounted, unknown;
#ifdef EXTEND_PASSME
    int rawNds, dualMode, ndsSelected;
    unsigned hold, ndsSamples;
    u16 ndsCrc;
#endif
} slot2;
#ifdef EXTEND_PASSME
enum { SLOT2_HOLD_FRAMES = 120 };
#endif

static u16 Slot2HeaderCrc(void)
{
    return Arm9SwiGetCrc16(0xffff, &gba, sizeof(gba));
}

static void DrawSlot2Label(int message)
{
    DrawMessage(&BootMenu.tiles[SLOT2].label, &TextLayouts.boot, message);
}

static void RemoveSlot2(void)
{
    MIi_CpuClear16(0, &slot2, sizeof(slot2));
    UpdateCardFlags(BOOT_HAS_SLOT2, 0);
    BootMenu.slot2 = BootMenu.slot2Present = 0;
    CancelMenuCardSelection(SLOT2);
    MIi_CpuClear16(0, &LaunchWork.gba, sizeof(LaunchWork.gba));
    MIi_CpuClear16(0, BootCartridge(), sizeof(*BootCartridge()));
    BootCartridge()->module.id = 0xffff;
    DrawSlot2Label(48);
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
static void DrawSlot2Mode(void)
{
    enum { NDS_TITLE = 164 };
    DrawSlot2Label(slot2.ndsSelected ? NDS_TITLE : 47);
}

int MenuSlot2NdsMode(void)
{
    return slot2.ndsSelected;
}

/* One transition per R press. Only a fresh press on this card starts the
 * two-second timer. Releasing R leaves the selected mode in place. */
int UpdateSlot2Mode(int pressed, int held)
{
    if (!held || BootMenu.focus.selected != SLOT2 || !BootMenu.slot2 ||
        !slot2.mounted || slot2.rawNds) {
        slot2.hold = 0;
        return 0;
    }
    if (slot2.dualMode) {
        if (!pressed)
            return 0;
    } else {
        if (pressed)
            slot2.hold = 0;
        else if (!slot2.hold || slot2.hold == SLOT2_HOLD_FRAMES)
            return 0;
        if (++slot2.hold < SLOT2_HOLD_FRAMES)
            return 0;
        if (!slot2.ndsSelected && (!GbaHeaderChecksumMatches(&gba) || !CheckSlot2Logo()))
            return 0;
    }
    slot2.ndsSelected = !slot2.ndsSelected;
    DrawSlot2Mode();
    return 1;
}

static int IsPassCard(void)
{
    /* FlashMe FP2: PASS game code or exact DSBooter title prefix. */
    return gba.gameCode == 0x53534150 || !CompareBytes(gba.title, "DSBooter", 8);
}
#endif

/* A board without a module ID may still map an executable ROM. Reject
 * constant and address-echo open bus reads. Display as a non-bootable module. */
static int SampleUnknownSlot2(void)
{
    u16 words[16];
    unsigned i;
    ReadSlot2Bytes(0, words, sizeof(words));
    for (i = 1; i < 16; i++) {
        if (words[i] != words[0] && words[i] != (u16)(words[0] + i)) {
            ReadSlot2Bytes(0, &gba, sizeof(gba));
            return 1;
        }
    }
    return 0;
}

#ifdef EXTEND_PASSME
static int Slot2LoaderStillPresent(void)
{
    return BootMenu.slot2 && slot2.mounted && slot2.ndsSelected &&
           SampleSlot2Header(&gba) &&
           Slot2HeaderCrc() == slot2.crc &&
           gba.fixed == 0x96 && GbaHeaderChecksumMatches(&gba) &&
           (!slot2.dualMode || IsPassCard()) && CheckSlot2Logo();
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
        slot2.hold = 0;
        return 0;
    }
    if (!slot2.rawNds && !Slot2LoaderStillPresent()) {
        RemoveSlot2();
        return 0;
    }
    staged = StageSlot2Nds(!slot2.rawNds, slot2.rawNds ? slot2.ndsCrc : slot2.crc);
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
    UpdateCardFlags(slot2.rawNds ? BOOT_SLOT1_READY | BOOT_CARD_EVENTS : 0, BOOT_SLOT2_NDS);
#else
    UpdateCardFlags(slot2.rawNds ? BOOT_SLOT1_READY : 0, BOOT_SLOT2_NDS);
#endif
    return 1;
}
#endif

/* Count three matching samples separately for GBA and raw NDS headers.
 * GBA 与原始 NDS 卡头分别计数，各自连续三次一致才确认。 */
static int StableHeader(u16 crc, u16 *last, unsigned *samples)
{
    if (*last != crc)
        *samples = 0;
    *last = crc;
    if (++*samples < 3)
        return 0;
    *samples = 0;
    return 1;
}

static inline int MatchesSlot2Identity(u8 fixed)
{
    const struct Slot2Identity *cart = BootCartridge();
    return gba.fixed == fixed && gba.moduleId == cart->module.id &&
           gba.gameCode == cart->gameCode && gba.makerCode == cart->makerCode;
}

static int KeepMountedSlot2(u8 fixed, u16 crc)
{
    if (!MatchesSlot2Identity(fixed) || (slot2.mounted && slot2.crc != crc))
        return 0;
#ifdef EXTEND_PASSME
    if (!slot2.mounted && BootMenu.slot2)
        slot2.dualMode = IsPassCard() && GbaHeaderChecksumMatches(&gba) && CheckSlot2Logo();
#endif
    slot2.mounted = 1;
    slot2.crc = crc;
    return 1;
}

void PollMenuSlot2(void)
{
    struct Slot2Identity *cart = BootCartridge();
    u16 crc;
    int game, unknown;

#ifdef EXTEND_PASSME
    if (slot2.rawNds) {
        if (SampleSlot2Nds(&crc) && crc == slot2.ndsCrc)
            return;
        RemoveSlot2();
    }
#endif
    if (BootMenu.slot2) {
        if (SampleSlot2Header(&gba) && KeepMountedSlot2(0x96, Slot2HeaderCrc()))
            return;
        RemoveSlot2();
    } else if (BootMenu.slot2Present && !slot2.unknown && WasSlot2Removed()) {
        RemoveSlot2();
    }
    if (GetFrameState()->frame % 4)
        return;
#ifdef EXTEND_PASSME
    if (SampleSlot2Nds(&crc)) {
        if (BootMenu.slot2Present)
            RemoveSlot2();
        slot2.samples = 0;
        if (StableHeader(crc, &slot2.ndsCrc, &slot2.ndsSamples)) {
            slot2.rawNds = slot2.ndsSelected = 1;
            BootMenu.slot2 = BootMenu.slot2Present = 1;
            DrawSlot2Mode();
        }
        return;
    }
    slot2.ndsSamples = 0;
#endif
    unknown = !SampleSlot2Header(&gba);
    if (unknown && !SampleUnknownSlot2()) {
        slot2.samples = 0;
        if (BootMenu.slot2Present)
            RemoveSlot2();
        return;
    }
    crc = Slot2HeaderCrc();
    if (BootMenu.slot2Present && (slot2.unknown || unknown)) {
        if (slot2.unknown && unknown && crc == slot2.crc)
            return;
        RemoveSlot2();
    }
    if (BootMenu.slot2Present) {
        /* A module and a game may share the same ID. */
        if (KeepMountedSlot2(LaunchWork.gba.fixed, crc))
            return;
        RemoveSlot2();
    }
    if (!StableHeader(crc, &slot2.crc, &slot2.samples))
        return;
    if (unknown) {
        slot2.unknown = 1;
        BootMenu.slot2Present = 1;
        DrawSlot2Label(49);
        return;
    }
    /* Only a verified GBA game can be launched. Other present modules use
     * the same non-selectable message as the initial menu. */
    game = gba.fixed == 0x96 && CheckSlot2Logo();
    if ((game && !GbaHeaderChecksumMatches(&gba)) ||
        (!game && gba.moduleId == 0xffff) || !SampleSlot2Header(&gba) ||
        crc != Slot2HeaderCrc())
        return;

    MIi_CpuCopy16(&gba, &LaunchWork.gba, sizeof(gba));
    cart->module.id = gba.moduleId;
    MI_CpuCopy8(gba.info, cart->info, sizeof(cart->info));
    cart->makerCode = gba.makerCode;
    cart->gameCode = gba.gameCode;
    cart->removed = 0;
    cart->checkGameCode = game;
    if (game)
        InitSlot2Device();
    UpdateCardFlags(BOOT_HAS_SLOT2, game ? BOOT_HAS_SLOT2 : 0);
    slot2.mounted = 1;
    BootMenu.slot2 = game;
    BootMenu.slot2Present = 1;
#ifdef EXTEND_PASSME
    slot2.dualMode = game && IsPassCard();
#endif
    DrawSlot2Label(game ? 47 : 49);
}

#endif
