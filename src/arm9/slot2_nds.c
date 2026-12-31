#ifdef EXTEND_PASSME
#include "arm9/cache.h"
#include "byte_memory.h"
#include "card_banner.h"
#include "boot_info.h"
#include "boot_shared.h"
#include "passme_image.h"
#include "legacy_slot1.h"
#include "nitro/mi.h"

#define PROGRAM_BASE 0x02000000
#define PROGRAM_END  SLOT2_WORK_ADDRESS

extern const u8 Slot2TailStart[], Slot2TailEnd[];
int ReadSlot2Bytes(u32 offset, void *buffer, u32 bytes);
u32 Arm9SwiGetCrc16(u32 seed, const void *data, u32 size);
void DrainWriteBuffer(void);

static struct CardHeader sample;
u32 Slot2BootRequest;

static int InRange(u32 start, u32 length, u32 low, u32 high)
{
    return start >= low && start < high && length && length <= high - start;
}

static int ValidImage(u32 offset, u32 entry, const struct ImageRange *image, u32 limit)
{
    return !((offset | image->start | image->length) & 3) &&
           InRange(offset, image->length, 0x160, limit) &&
           entry >= image->start && entry - image->start < image->length &&
           ((entry & 1) || !(entry & 3));
}

int ValidNdsImages(const struct CardHeader *header, u32 limit)
{
    const struct ImageRange *a = &header->arm9, *b = &header->arm7;

    if (limit > 0x02000000 ||
        !ValidImage(header->arm9Offset, header->arm9Entry, a, limit) ||
        !ValidImage(header->arm7Offset, header->arm7Entry, b, limit) ||
        !InRange(a->start, a->length, PROGRAM_BASE, PROGRAM_END) ||
        !(InRange(b->start, b->length, PROGRAM_BASE, PROGRAM_END) ||
          InRange(b->start, b->length, 0x037f8000, 0x0380f000) ||
          (InRange(b->start, b->length, SLOT2_STAGE_END, MAIN_LIMIT) &&
           b->length <= SLOT2_STAGE_END - SLOT2_STAGE_BASE)) ||
        (a->start < b->start + b->length && b->start < a->start + a->length) ||
        (header->arm9Offset < header->arm7Offset + b->length &&
         header->arm7Offset < header->arm9Offset + a->length))
        return 0;
    return 1;
}

/* Raw, linearly mapped homebrew. Never use the live Slot-1 header as scratch. */
int SampleSlot2Nds(u16 *crc)
{
    u16 high;

    if (!ReadSlot2Bytes(0x2a, &high, 2))
        return -1;
    if (high < 0x200 || high >= 0x228)
        return 0;
    if (!ReadSlot2Bytes(0, &sample, sizeof(sample)))
        return -1;
    /* Old loaders may leave the capacity and checksum fields unset.
     * Bound both programs by the actual Slot-2 window, then fingerprint the live header. */
    if (!ValidNdsImages(&sample, 0x02000000))
        return 0;
    *crc = Arm9SwiGetCrc16(0xffff, &sample, sizeof(sample) - 2);
    return *crc == sample.headerCrc ||
           ((!sample.headerCrc || sample.headerCrc == 0xffff) && MatchesBiosLogo(sample.logo));
}

int ReadSlot2Banner(struct CardBanner *banner)
{
    u32 off = sample.bannerOffset;
    return !(off & 1) && InRange(off, sizeof(*banner), sizeof(sample), 0x02000000) &&
           ReadSlot2Bytes(off, banner, sizeof(*banner)) && ValidateMenuBanner(banner);
}

/* Read the live header at every checkpoint.
 * 每个检查点均重新读取卡头。 */
static int SameImage(u16 expected)
{
    u16 crc;
    return SampleSlot2Nds(&crc) == 1 && crc == expected;
}

/* Request a reversible ARM7 check before touching the live program or UI.
 * ARM7 normally wakes once per frame. Restore only the Slot-2 owner bit. */
static int TestHandoff(u32 request)
{
    u32 prior = BOOT_SHARED->arm9State;
    u32 idle = BOOT_SHARED->arm7State;
    u32 left = SLOT2_WAIT_LIMIT;
    u16 owner = EXMEMCNT & SLOT2_ARM7;
    u32 reply;

    if (request == SLOT2_TEST_CARD) {
        if (CARTRIDGE_LOCK->flag || CARTRIDGE_LOCK->owner)
            return 0;
        EXMEMCNT |= SLOT2_ARM7;
        (void)EXMEMCNT;
    }
    BOOT_SHARED->arm9State = request;
    do {
        reply = BOOT_SHARED->arm7State;
    } while (reply != SLOT2_TEST_OK && reply != SLOT2_TEST_FAILED && --left);
    BOOT_SHARED->arm9State = prior;
    left = SLOT2_WAIT_LIMIT;
    while (BOOT_SHARED->arm7State != idle && --left) {}
    if (request == SLOT2_TEST_CARD && !owner)
        EXMEMCNT &= ~SLOT2_ARM7;
    return left && reply == SLOT2_TEST_OK;
}

int TestNdsHandoff(void)
{
    return TestHandoff(SLOT2_TEST_IMAGE);
}

void CommitNdsImage(const struct CardHeader *header)
{
    u32 size = Slot2TailEnd - Slot2TailStart;
    /* Keep the real destination in the header. ARM7 copies the staged
     * words only after ARM9 has left P1 and ARM7 has left its C stack. */
    MIi_CpuCopy32(header, CARD_HEADER, sizeof(*header));
    MIi_CpuCopy32(Slot2TailStart, (void *)SLOT2_WORK_ADDRESS, size);
    CleanDataCacheRange((void *)SLOT2_WORK_ADDRESS, size);
    Slot2BootRequest = SLOT2_IMAGE_BOOT;
}

/* Re-read the entire payload in a separate pass. The work area is unused
 * until the raw tail is installed. A matching header alone is insufficient. */
static int VerifyProgram(u32 offset, u32 dst, u32 length)
{
    u32 *buffer = (u32 *)SLOT2_WORK_ADDRESS;
    while (length) {
        u32 n = length > SLOT2_PROBE_BYTES ? SLOT2_PROBE_BYTES : length;
        if (!ReadSlot2Bytes(offset, buffer, n) || CompareBytes(buffer, (void *)dst, n))
            return 0;
        dst += n;
        offset += n;
        length -= n;
    }
    return 1;
}

static int CopyProgram(u32 offset, u32 dst, u32 length)
{
    if (!ReadSlot2Bytes(offset, (void *)dst, length))
        return 0;
    CleanDataCacheRange((void *)dst, length);
    return 1;
}

/* Return zero before any program writes, negative after a partial load,
 * or one when both CPUs can commit to the handoff. */
int StageSlot2Nds(int pass, u16 expected)
{
    if (!DrainLegacyRequest())
        return 0;
    if (pass) {
        if (!CopyProgram(0, SLOT2_WORK_ADDRESS, SLOT2_PROBE_BYTES))
            return 0;
        DrainWriteBuffer();
        if (Arm9SwiGetCrc16(0xffff, (void *)SLOT2_WORK_ADDRESS, sizeof(struct GbaHeader)) != expected ||
            !TestHandoff(SLOT2_TEST_CARD))
            return 0;
        Slot2BootRequest = SLOT2_CARD_BOOT;
    } else {
        u32 dst;
        if (!SameImage(expected) || !TestNdsHandoff())
            return 0;
        dst = sample.arm7.start;
        if (dst >= SLOT2_STAGE_END)
            dst = SLOT2_STAGE_BASE;
        if (!CopyProgram(sample.arm9Offset, sample.arm9.start, sample.arm9.length) ||
            !CopyProgram(sample.arm7Offset, dst, sample.arm7.length) ||
            !SameImage(expected))
            return -1;
        if (!VerifyProgram(sample.arm9Offset, sample.arm9.start, sample.arm9.length) ||
            !VerifyProgram(sample.arm7Offset, dst, sample.arm7.length) ||
            !SameImage(expected))
            return -1;
        CommitNdsImage(&sample);
    }
    DrainWriteBuffer();
    return 1;
}
#endif
