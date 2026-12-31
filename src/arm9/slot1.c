#include "types.h"
#include "boot_launch.h"
#include "bus_lock.h"

#define AUX_CONTROL_HIGH (*(volatile u8 *)0x040001a1)
#define ROM_CONTROL (*(volatile u32 *)0x040001a4)
#define CARD_COMMAND ((volatile u8 *)0x040001a8)
#define CARD_DATA (*(volatile u32 *)0x04100010)
#define CARD_ID (*(const u32 *)0x027ff800)
#define CARD_TIMING (*(const u32 *)0x027ffe60)
#define BLOCK_SIZE 0x200

#ifdef EXTEND_HOTPLUG
#include "arm9/cache.h"
#include "boot_info.h"
#include "byte_memory.h"
#include "menu_card_io.h"
#include "nitro/mi.h"

void DrainWriteBuffer(void);
static u16 menuLock;
int MenuCardsActive;
static int outstanding;
static u32 menuTicket;

void RetireCardRequests(void)
{
    /* Advance the generation AND change the next FIFO tag.
     * 换卡时切换代次，同时错开下一条消息的尾号。 */
    menuTicket = (menuTicket + 0x10001) & 0x3fffffff;
}
static int transportBusy;
u32 MenuCardBuffer[sizeof(struct MenuCardRead) / 4 + 7];

/* ARM7 services menu reads only. / 仅菜单读卡走 ARM7 请求。 */
static int MenuRead(u32 op, u32 offset, u32 timing, u32 *dst, unsigned count, u32 *chipId)
{
    struct MenuCardRead *r = (struct MenuCardRead *)(((u32)MenuCardBuffer + 31) & ~31UL);
    unsigned i, limit = op == MENU_PROBE ? 0xc0000 : 0x40000;
    transportBusy = 1;
    if (outstanding) {
        InvalidateDataCacheRange(r, 32);
        if (r->result == MENU_PENDING) {
            /* Drain a timed-out request without replaying its card command.
             * 等待旧请求结束，不在新卡上重发旧读卡命令。 */
            SendBootWord((u32)r | (r->ticket & MENU_TAG_MASK) | MENU_DRAIN);
            return 0;
        }
        outstanding = 0;
    }
    menuTicket = (menuTicket + 1) & 0x3fffffff;
    r->ticket = menuTicket;
    r->op = op;
    r->offset = offset;
    r->timing = timing;
    if (op == MENU_PAGE)
        r->data[0] = count; /* Number of words needed before draining the page. */
    r->owner = CARD_LOCK->owner;
    r->result = MENU_PENDING;
    /* Startup BSS clearing can still own dirty lines in the reply area. */
    CleanDataCacheRange(r, sizeof(*r));
    DrainWriteBuffer();
    if (SendBootWord((u32)r | (menuTicket & MENU_TAG_MASK)))
        return 0;
    outstanding = 1;
    for (i = 0; i < limit; ++i) {
        InvalidateDataCacheRange(r, 32);
        if (r->result != MENU_PENDING) {
            outstanding = 0;
            transportBusy = 0;
            if (r->result == CardReply(menuTicket, MENU_EMPTY))
                return PROBE_EMPTY;
            if (r->result != CardReply(menuTicket, MENU_OK))
                return 0;
            if (count) {
                InvalidateDataCacheRange(r->data, count * 4);
                MIi_CpuCopy32(r->data, dst, count * 4);
            }
            if (op == MENU_PROBE) {
                if (r->headerCrc != ((const struct CardHeader *)dst)->headerCrc)
                    return 0;
                *chipId = r->chipId;
            }
            return 1;
        }
    }
    return 0;
}

int ProbeMenuCard(u32 *header, u32 *chipId, int allowLegacy)
{
    int ok;
    if (TryLockShared(menuLock, CARD_LOCK, 0))
        return -1;
    if (header) {
        ok = MenuRead(MENU_PROBE, 0, 0, header, sizeof(struct CardHeader) / 4, chipId);
#ifdef EXTEND_HOTPLUG
        /* Require a completed empty reply before probing the accessory.
         * 连续读到空响应后才探测配件，通信失败时不发配件命令。 */
        if (allowLegacy && ok == PROBE_EMPTY &&
            MenuRead(MENU_LEGACY, 0, 0, 0, 0, 0))
            ok = PROBE_LEGACY;
#endif
    } else {
        u32 id;
        ok = MenuRead(MENU_ID, 0, CARD_TIMING, &id, 1, 0);
        ok = ok ? ok == PROBE_CARD && id == CARD_ID : -1;
    }
    UnlockCard(menuLock);
    return transportBusy ? -1 : ok;
}

/* Download Play reuses CARD_HEADER. Snapshot the bus timing before staging.
 * 下载页面会复用卡头，切换前保存时序。 */
static u32 backgroundTiming, backgroundId, candidateId;
static unsigned backgroundSamples;
static int initializedCard;

static u32 sampleOffset, sampleBytes;
static u8 backgroundSample[BLOCK_SIZE];

void SnapshotBackgroundCard(u32 offset, const u8 *data, u32 bytes)
{
    sampleBytes = bytes <= BLOCK_SIZE ? bytes : 0;
    sampleOffset = offset;
    if (sampleBytes)
        MI_CpuCopy8(data, backgroundSample, sampleBytes);
    initializedCard = (BOOT_FLAGS & BOOT_SLOT1_READY) != 0;
    backgroundId = initializedCard ? CARD_ID : 0;
    backgroundTiming = CARD_TIMING;
    backgroundSamples = 0;
}

/* Keep using the original timings after Download Play reuses the header.
 * 联机下载会复用卡头，后台复核只读进入子界面前保存的时序和样本。 */
int BackgroundCardChanged(u32 *page, int checkContent)
{
    u32 id = 0;
    int ok, different;
    if (TryLockShared(menuLock, CARD_LOCK, 0))
        return -1;
    ok = MenuRead(initializedCard ? MENU_ID : MENU_PRESENCE, 0, backgroundTiming, &id, 1, 0);
    different = ok == PROBE_EMPTY;
    if (ok == PROBE_CARD && initializedCard && id == backgroundId && sampleBytes &&
        (checkContent || backgroundSamples)) {
        ok = MenuRead(MENU_PAGE, sampleOffset, backgroundTiming, page, BLOCK_SIZE / 4, 0);
        if (ok)
            different = CompareBytes(page, backgroundSample, sampleBytes);
    }
    UnlockCard(menuLock);
    if (!ok)
        return -1;
    if (!initializedCard && id == 0xffffffff)
        id = 0;
    if (!different && id == backgroundId) {
        if (!initializedCard || !backgroundSamples || sampleBytes) {
            backgroundSamples = 0;
            return 0;
        }
    } else if (!backgroundSamples || candidateId != id) {
        backgroundSamples = 1;
        candidateId = id;
        return 0;
    }
    backgroundSamples = 0;
    backgroundId = id;
    initializedCard = 0;
    return 1;
}

int ProbeMenuPage(u32 offset, u32 *page)
{
    int ok;
    if (TryLockShared(menuLock, CARD_LOCK, 0))
        return -1;
    ok = MenuRead(MENU_PAGE, offset, CARD_TIMING, page, BLOCK_SIZE / 4, 0);
    UnlockCard(menuLock);
    /* A failed transfer supplies no evidence of a different card. */
    return ok ? 1 : -1;
}

/* The last page only needs to supply the requested tail. */
int ReadMenuCardData(u32 offset, void *dst, int size)
{
    u32 *out = (u32 *)dst;
    if (size <= 0 || (size & 3))
        return 0;
    while (size > 0) {
        int bytes = size < BLOCK_SIZE ? size : BLOCK_SIZE;
        if (!MenuRead(MENU_PAGE, offset, CARD_TIMING, out, bytes / 4, 0))
            return 0;
        out += bytes / 4;
        offset += bytes;
        size -= bytes;
    }
    return 1;
}
#endif

#define DATA_READY 0x00800000UL
#define BUSY 0x80000000UL
static struct {
    int pending;
    u32 timing;
    u16 lockId, changed;
} card;

static void WriteCardCommand(const u32 *command);
static void ReadCardBlock(u32 offset, void *dst, int size);
static void RequestCardId(void);
static int CardPollingEnabled(void);
static int CardIdPending(void);

void InitCardPolling(void)
{
    card.lockId = AllocateLockId();
    card.timing = CARD_TIMING;
#ifdef EXTEND_HOTPLUG
    menuLock = card.lockId;
    MenuCardsActive = 0;
#endif
}

static inline int CardHeaderMatchedAtBoot(void)
{
    return (BOOT_FLAGS & 2) ? 1 : 0;
}

int PollCardChange(void)
{
    /* Keep the lock until the ID arrives. / 等待读回卡带 ID 期间保持总线锁。 */
    if (!CardPollingEnabled())
        return 0;
    switch (card.pending) {
    case 0:
        if (!TryLockCard(card.lockId)) {
            RequestCardId();
            card.pending = 1;
        }
        break;
    case 1:
        if (ROM_CONTROL & DATA_READY) {
            if (CARD_DATA != CARD_ID && CardHeaderMatchedAtBoot())
                card.changed = 1;
            UnlockCard(card.lockId);
            card.pending = 0;
        }
        break;
    }
    return card.changed;
}

void WaitForCardId(void)
{
    while (CardIdPending())
        PollCardChange();
}

#ifdef EXTEND_HOTPLUG
/* Finish the last boot ID read before the menu takes the bus.
 * 菜单接管总线前，先收完开机阶段的卡带 ID。 */
void BeginMenuCards(void)
{
    WaitForCardId();
    MenuCardsActive = 1;
}
#endif

static int CardIdPending(void)
{
    return card.pending == 1;
}

static int CardPollingEnabled(void)
{
    return (BOOT_FLAGS & 0x200) != 0;
}

static void RequestCardId(void)
{
    u32 command[2];
    command[0] = 0;
    command[1] = 0xb8000000;
    WriteCardCommand(command);
    ROM_CONTROL = card.timing | 0xa7000000;
}

void ReadCardData(u32 offset, void *dst, int size)
{
    int left = size;

    while (left > 0) {
        if (left >= BLOCK_SIZE)
            size = BLOCK_SIZE;
        else
            size = left;
        ReadCardBlock(offset, dst, size);
        offset += size;
        dst = (u8 *)dst + size;
        left -= size;
    }
}

static void ReadCardBlock(u32 offset, void *dst, int size)
{
    u32 command[2];
    u32 out = (u32)dst;
    u32 end;
    u32 status;

    command[0] = offset << 24;
    command[1] = 0xb7000000 | (offset >> 8);
    WriteCardCommand(command);
    ROM_CONTROL = CARD_TIMING | 0xa1000000;
    end = out + size;
    /* Drain all 512 bytes, including a short final read. / 尾块不足 512 字节也要读完整块。 */
    do {
        status = ROM_CONTROL;
        if (status & DATA_READY) {
            u32 word = CARD_DATA;
            if (out < end)
                *(u32 *)out = word;
            out += 4;
        }
    }
    while (status & BUSY);
}

static void WriteCardCommand(const u32 *command)
{
    int i;
    volatile u8 *out;

    AUX_CONTROL_HIGH = 0x80;
    for (i = 0, out = CARD_COMMAND; i < 2; i++) {
        u32 word = command[1 - i];
        out[0] = word >> 24;
        out[1] = word >> 16;
        out[2] = word >> 8;
        out[3] = word;
        out += 4;
    }
}
