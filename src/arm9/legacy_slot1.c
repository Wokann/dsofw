#ifdef EXTEND_PASSME
#include "arm9/cache.h"
#include "boot_transfer.h"
#include "legacy_slot1.h"
#include "nitro/mi.h"
#include "passme_image.h"

int TryLockShared(u16 id, struct BusLock *lock, BusCallback acquire);
void UpdateCardFlags(u32 mask, u32 value);
void DrainWriteBuffer(void);
u32 Arm9SwiGetCrc16(u32 seed, const void *data, u32 size);

static u32 ticket;
static u32 menuHeader[128];
static int draining;

/* Keep the lock and mailbox until ARM7 has finished the old transfer.
 * ARM7 确认旧传输结束前保留总线锁和邮箱，后续帧继续回收。 */
int DrainLegacyRequest(void)
{
    const void *base = (const void *)LEGACY_IO;
    if (!draining)
        return 1;
    InvalidateDataCacheRange(base, 32);
    if (LEGACY_IO->result != CardReply(ticket, LEGACY_DRAINED)) {
        if (SendBootWord(ticket | LEGACY_DRAIN))
            return 0;
        InvalidateDataCacheRange(base, 32);
        if (LEGACY_IO->result != CardReply(ticket, LEGACY_DRAINED))
            return 0;
    }
    UnlockCard(draining);
    FreeLockId(draining);
    draining = 0;
    return 1;
}

/* Keep the bus on ARM7 for the entire transfer. Each reply owns full cache lines.
 * ARM7 一次持有总线，逐页应答。控制行与数据页分开维护缓存。 */
static int LegacyRead(u32 op, u32 offset)
{
    volatile struct LegacyRequest *r = LEGACY_IO;
    const void *base = (const void *)r;
    unsigned left = 0x100000;

    ticket = LEGACY_TAG | ((ticket + 1) & (LEGACY_DRAIN - 1));
    r->ticket = ticket;
    r->result = LEGACY_PENDING;
    r->owner = CARD_LOCK->owner;
    r->op = op;
    r->offset = offset;
    CleanDataCacheRange(base, 32);
    DrainWriteBuffer();
    if (SendBootWord(ticket))
        return 0;
    do {
        InvalidateDataCacheRange(base, 32);
        if (r->result != LEGACY_PENDING) {
            if (r->ticket != ticket || r->result != CardReply(ticket, LEGACY_OK))
                return 0;
            InvalidateDataCacheRange((const void *)r->page, sizeof(r->page));
            return 1;
        }
    } while (--left);
    return 0;
}

/* Compare a second pass against staged RAM, including a short last page.
 * 第二遍逐字复核暂存程序，末页只比较程序实际占用的部分。 */
static int TransferLegacyImage(u32 offset, u32 addr, u32 bytes, u32 *written)
{
    u32 *dst = (u32 *)addr;
    u32 remaining = bytes / 4;
    while (remaining) {
        u32 count = remaining > 128 ? 128 : remaining;
        u32 i;
        if (!LegacyRead(LEGACY_PAGE, offset))
            return 0;
        for (i = 0; i < count; ++i) {
            if (!written) {
                if (dst[i] != LEGACY_IO->page[i])
                    return 0;
            } else {
                dst[i] = LEGACY_IO->page[i];
            }
        }
        if (written)
            *written += count * 4;
        dst += count;
        remaining -= count;
        offset += 0x200;
    }
    if (written)
        CleanDataCacheRange((void *)addr, bytes);
    return 1;
}

static void DiscardLegacyImage(u32 addr, u32 bytes)
{
    if (bytes) {
        MIi_CpuClear32(0, (void *)addr, bytes);
        CleanDataCacheRange((void *)addr, bytes);
    }
}

static int MenuHeaderMatches(void)
{
    unsigned i;
    if (!LegacyRead(LEGACY_PAGE, 0))
        return 0;
    for (i = 0; i < 128; ++i)
        if (LEGACY_IO->page[i] != menuHeader[i])
            return 0;
    return 1;
}

static int ReadMenuFlash(void)
{
    const struct CardHeader *header = (const struct CardHeader *)menuHeader;
    u32 dst, i, written9 = 0, written7 = 0;
    if (!LegacyRead(LEGACY_OPEN, 0))
        return 0;
    for (i = 0; i < 128; ++i)
        menuHeader[i] = LEGACY_IO->page[i];

    /* V7 compares the logo CRC at 0x15c. A4 carries offset bits 8..23.
     * V7 比较 0x15C 的标志校验值，A4 仅携带偏移的第 8 至 23 位。 */
    if (Arm9SwiGetCrc16(0xffff, header->logo, sizeof(header->logo)) != header->logoCrc ||
        ((header->arm9Offset | header->arm7Offset) & 0x1ff) ||
        !ValidNdsImages(header, LEGACY_LIMIT))
        return 0;
    dst = header->arm7.start >= SLOT2_STAGE_END ? SLOT2_STAGE_BASE : header->arm7.start;
    if (TransferLegacyImage(header->arm9Offset, header->arm9.start, header->arm9.length, &written9) &&
        TransferLegacyImage(header->arm7Offset, dst, header->arm7.length, &written7) &&
        TransferLegacyImage(header->arm9Offset, header->arm9.start, written9, 0) &&
        TransferLegacyImage(header->arm7Offset, dst, written7, 0) &&
        MenuHeaderMatches() && LegacyRead(LEGACY_CLOSE, 0))
        return 1;
    /* Do not erase untouched RAM when removal interrupts a page read.
     * 中途拔卡只清理已写入的字节，不扩大到未装载的区域。 */
    DiscardLegacyImage(header->arm9.start, written9);
    DiscardLegacyImage(dst, written7);
    DrainWriteBuffer();
    return 0;
}

static int BootLegacySlot1(void)
{
    int id, ok;
    if ((BOOT_FLAGS & (BOOT_REQUEST | BOOT_HAS_SLOT1 | BOOT_SLOT1_READY)) ||
        BOOT_SHARED->arm7State != WAIT_REQUEST || !TestNdsHandoff())
        return 0;
    id = AllocateLockId();
    if (id < 0)
        return 0;
    if (TryLockShared(id, CARD_LOCK, 0)) {
        FreeLockId(id);
        return 0;
    }
    InvalidateDataCacheRange((const void *)LEGACY_IO, sizeof(*LEGACY_IO));
    ok = ReadMenuFlash();
    if (!ok) {
        draining = id;
        DrainLegacyRequest();
        return 0;
    }
    UnlockCard(id);
    FreeLockId(id);
    CommitNdsImage((const struct CardHeader *)menuHeader);
    DrainWriteBuffer();
    UpdateCardFlags(0, BOOT_SLOT2_NDS);
    return 1;
}

/* One attempt per hold, even if no accessory responds.
 * 持续按住只尝试一次，松开后才能重试。 */
int CheckLegacyShortcut(int held)
{
    enum { HOLD_FRAMES = 45 };
    static unsigned frames;
    int ready = DrainLegacyRequest();
    if (!held)
        frames = 0;
    else if (ready && frames < HOLD_FRAMES && ++frames == HOLD_FRAMES)
        return BootLegacySlot1() ? 1 : -1;
    return 0;
}
#endif
