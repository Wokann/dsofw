#if defined(EXTEND_HOTPLUG) || defined(EXTEND_PASSME)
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
static unsigned slot2Samples;
static u16 lastSlot2Crc;
static int slot2Mounted;
#ifdef EXTEND_PASSME
static int rawNds, dualMode, ndsSelected;
enum { SLOT2_HOLD_FRAMES = 120 };
static unsigned slot2Hold;
static unsigned ndsSamples;
static u16 ndsCrc;
#endif
static int unknownSlot2;

static void RemoveSlot2(void)
{
    unknownSlot2 = 0;
#ifdef EXTEND_PASSME
    slot2Hold = 0;
    rawNds = dualMode = ndsSelected = ndsSamples = 0;
#endif
    UpdateCardFlags(BOOT_HAS_SLOT2, 0);
    slot2Mounted = 0;
    slot2Samples = 0;
    BootMenu.slot2 = BootMenu.slot2Present = 0;
    CancelMenuCardSelection(SLOT2);
    MIi_CpuClear16(0, &LaunchWork.gba, sizeof(LaunchWork.gba));
    MIi_CpuClear16(0, BootCartridge(), sizeof(*BootCartridge()));
    BootCartridge()->module.id = 0xffff;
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
static void DrawSlot2Mode(void)
{
    enum { NDS_TITLE = 164 };
    DrawMessage(&BootMenu.tiles[SLOT2].label, &TextLayouts.boot, ndsSelected ? NDS_TITLE : 47);
}

int MenuSlot2NdsMode(void)
{
    return ndsSelected;
}

/* One transition per R press. Only a fresh press on this card starts the
 * two-second timer. Releasing R leaves the selected mode in place. */
int UpdateSlot2Mode(int pressed, int held)
{
    if (!held || BootMenu.focus.selected != SLOT2 || !BootMenu.slot2 ||
        !slot2Mounted || rawNds) {
        slot2Hold = 0;
        return 0;
    }
    if (dualMode) {
        if (!pressed)
            return 0;
    } else {
        if (pressed)
            slot2Hold = 0;
        else if (!slot2Hold || slot2Hold == SLOT2_HOLD_FRAMES)
            return 0;
        if (++slot2Hold < SLOT2_HOLD_FRAMES)
            return 0;
        if (!ndsSelected && (!GbaHeaderChecksumMatches(&gba) || !CheckSlot2Logo()))
            return 0;
    }
    ndsSelected = !ndsSelected;
    DrawSlot2Mode();
    return 1;
}

static int IsPassCard(void)
{
    /* FlashMe FP2: PASS game code or exact DSBooter title prefix. */
    const u8 *t = gba.title;
    return gba.gameCode == 0x53534150 ||
           (t[0] == 'D' && t[1] == 'S' && t[2] == 'B' && t[3] == 'o' &&
            t[4] == 'o' && t[5] == 't' && t[6] == 'e' && t[7] == 'r');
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
    return BootMenu.slot2 && slot2Mounted && ndsSelected &&
           SampleSlot2Header(&gba) &&
           Arm9SwiGetCrc16(0xffff, &gba, sizeof(gba)) == lastSlot2Crc &&
           gba.fixed == 0x96 && GbaHeaderChecksumMatches(&gba) &&
           (!dualMode || IsPassCard()) && CheckSlot2Logo();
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
        slot2Hold = 0;
        return 0;
    }
    if (!rawNds && !Slot2LoaderStillPresent()) {
        RemoveSlot2();
        return 0;
    }
    staged = StageSlot2Nds(!rawNds, rawNds ? ndsCrc : lastSlot2Crc);
    if (!staged) {
        /* The program areas and the live Slot-1 header are still intact. */
        RemoveSlot2();
        return 0;
    }
    if (staged < 0) {
        /* The two slots use the same program RAM. Discard a partial load. */
#ifdef EXTEND_HOTPLUG
        RemoveMenuSlot1();
#else
        UpdateCardFlags(BOOT_HAS_SLOT1 | BOOT_SLOT1_READY, 0);
        BootMenu.slot1 = 0;
#endif
        RemoveSlot2();
        return 0;
    }
    /* Only raw images have replaced the staged Slot-1 program. */
#ifdef EXTEND_HOTPLUG
    UpdateCardFlags(rawNds ? BOOT_SLOT1_READY | BOOT_CARD_EVENTS : 0, BOOT_SLOT2_NDS);
#else
    UpdateCardFlags(rawNds ? BOOT_SLOT1_READY : 0, BOOT_SLOT2_NDS);
#endif
    return 1;
}
#endif

void PollMenuSlot2(void)
{
    struct Slot2Identity *cart = BootCartridge();
    u16 crc;
    int i, game, unknown;

#ifdef EXTEND_PASSME
    if (rawNds) {
        if (SampleSlot2Nds(&crc) && crc == ndsCrc)
            return;
        RemoveSlot2();
    }
#endif
    if (BootMenu.slot2) {
        if (SampleSlot2Header(&gba) && gba.fixed == 0x96 && gba.gameCode == cart->gameCode &&
            gba.moduleId == cart->module.id && gba.makerCode == cart->makerCode) {
            crc = Arm9SwiGetCrc16(0xffff, &gba, sizeof(gba));
            if (!slot2Mounted || lastSlot2Crc == crc) {
#ifdef EXTEND_PASSME
                if (!slot2Mounted)
                    dualMode = IsPassCard() && GbaHeaderChecksumMatches(&gba) && CheckSlot2Logo();
#endif
                slot2Mounted = 1;
                lastSlot2Crc = crc;
                return;
            }
        }
        RemoveSlot2();
    } else if (BootMenu.slot2Present && !unknownSlot2 && WasSlot2Removed()) {
        RemoveSlot2();
    }
    if (GetFrameState()->frame % 4)
        return;
#ifdef EXTEND_PASSME
    if (SampleSlot2Nds(&crc)) {
        if (BootMenu.slot2Present)
            RemoveSlot2();
        slot2Samples = 0;
        if (ndsCrc != crc)
            ndsSamples = 0;
        ndsCrc = crc;
        if (++ndsSamples >= 3) {
            rawNds = ndsSelected = 1;
            BootMenu.slot2 = BootMenu.slot2Present = 1;
            DrawSlot2Mode();
        }
        return;
    }
    ndsSamples = 0;
#endif
    unknown = !SampleSlot2Header(&gba);
    if (unknown && !SampleUnknownSlot2()) {
        slot2Samples = 0;
        if (BootMenu.slot2Present)
            RemoveSlot2();
        return;
    }
    crc = Arm9SwiGetCrc16(0xffff, &gba, sizeof(gba));
    if (BootMenu.slot2Present && (unknownSlot2 || unknown)) {
        if (unknownSlot2 && unknown && crc == lastSlot2Crc)
            return;
        RemoveSlot2();
    }
    if (BootMenu.slot2Present) {
        /* A module and a game may share the same ID. */
        if (gba.moduleId == cart->module.id && gba.fixed == LaunchWork.gba.fixed &&
            gba.gameCode == cart->gameCode && gba.makerCode == cart->makerCode &&
            (!slot2Mounted || lastSlot2Crc == crc)) {
            slot2Mounted = 1;
            lastSlot2Crc = crc;
            return;
        }
        RemoveSlot2();
    }
    if (crc != lastSlot2Crc)
        slot2Samples = 0;
    lastSlot2Crc = crc;
    if (++slot2Samples < 3)
        return;
    slot2Samples = 0;
    if (unknown) {
        unknownSlot2 = 1;
        BootMenu.slot2Present = 1;
        DrawMessage(&BootMenu.tiles[SLOT2].label, &TextLayouts.boot, 49);
        return;
    }
    /* Only a verified GBA game can be launched. Other present modules use
     * the same non-selectable message as the initial menu. */
    game = gba.fixed == 0x96 && CheckSlot2Logo();
    if ((game && !GbaHeaderChecksumMatches(&gba)) ||
        (!game && gba.moduleId == 0xffff) || !SampleSlot2Header(&gba) ||
        crc != Arm9SwiGetCrc16(0xffff, &gba, sizeof(gba)))
        return;

    MIi_CpuCopy16(&gba, &LaunchWork.gba, sizeof(gba));
    cart->module.id = gba.moduleId;
    for (i = 0; i < 3; i++)
        cart->info[i] = gba.info[i];
    cart->makerCode = gba.makerCode;
    cart->gameCode = gba.gameCode;
    cart->removed = 0;
    cart->checkGameCode = game;
    if (game)
        InitSlot2Device();
    UpdateCardFlags(BOOT_HAS_SLOT2, game ? BOOT_HAS_SLOT2 : 0);
    slot2Mounted = 1;
    BootMenu.slot2 = game;
    BootMenu.slot2Present = 1;
#ifdef EXTEND_PASSME
    dualMode = game && IsPassCard();
#endif
    DrawMessage(&BootMenu.tiles[SLOT2].label, &TextLayouts.boot, game ? 47 : 49);
}

#endif
