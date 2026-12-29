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
static int unknownSlot2;

static void RemoveSlot2(void)
{
    unknownSlot2 = 0;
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


void PollMenuSlot2(void)
{
    struct Slot2Identity *cart = BootCartridge();
    u16 crc;
    int i, game, unknown;

    if (BootMenu.slot2) {
        if (SampleSlot2Header(&gba) && gba.fixed == 0x96 && gba.gameCode == cart->gameCode &&
            gba.moduleId == cart->module.id && gba.makerCode == cart->makerCode) {
            crc = Arm9SwiGetCrc16(0xffff, &gba, sizeof(gba));
            if (!slot2Mounted || lastSlot2Crc == crc) {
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
    DrawMessage(&BootMenu.tiles[SLOT2].label, &TextLayouts.boot, game ? 47 : 49);
}

#endif
