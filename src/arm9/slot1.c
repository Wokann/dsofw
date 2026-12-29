#include "types.h"
#include "boot_launch.h"
#include "bus_lock.h"

#ifndef EXTEND_HOTPLUG
#define AUX_CONTROL_HIGH (*(volatile u8 *)0x040001a1)
#define ROM_CONTROL (*(volatile u32 *)0x040001a4)
#define CARD_COMMAND ((volatile u8 *)0x040001a8)
#define CARD_DATA (*(volatile u32 *)0x04100010)
#endif
#define CARD_ID (*(const u32 *)0x027ff800)
#define CARD_TIMING (*(const u32 *)0x027ffe60)
#define BLOCK_SIZE 0x200

#ifdef EXTEND_HOTPLUG
#include "arm9/cache.h"
#include "boot_info.h"
#include "menu_card_io.h"

void DrainWriteBuffer(void);
static u16 menuLock;
static int outstanding;
static int transportBusy;
u32 MenuCardBuffer[sizeof(struct MenuCardRead) / 4 + 7];

void InitCardPolling(void)
{
    menuLock = AllocateLockId();
}

/* Keep ARM9 ROMCTRL in its power-on state until the launch decision.
 * ARM7 handles one bounded request per FIFO message, under the menu lock. */
static int MenuRead(u32 op, u32 offset, u32 timing, u32 *dst, unsigned count)
{
    struct MenuCardRead *r = (struct MenuCardRead *)(((u32)MenuCardBuffer + 31) & ~31UL);
    unsigned i;
    transportBusy = 1;
    if (outstanding) {
        InvalidateDataCacheRange(r, 32);
        if (r->result == MENU_PENDING) {
            /* A lost FIFO word must not permanently disable hotplug. The
             * receiver ignores completed requests and checks the lock. */
            SendBootWord((u32)r);
            return 0;
        }
        outstanding = 0;
    }
    r->op = op;
    r->offset = offset;
    r->timing = timing;
    r->owner = CARD_LOCK->owner;
    r->result = MENU_PENDING;
    /* Startup BSS clearing can still own dirty lines in the reply area. */
    CleanDataCacheRange(r, sizeof(*r));
    DrainWriteBuffer();
    if (SendBootWord((u32)r))
        return 0;
    outstanding = 1;
    for (i = 0; i < 0x40000; ++i) {
        InvalidateDataCacheRange(r, 32);
        if (r->result != MENU_PENDING) {
            outstanding = 0;
            transportBusy = 0;
            if (r->result != MENU_OK)
                return 0;
            if (count)
                InvalidateDataCacheRange(r->data, count * 4);
            for (i = 0; i < count; ++i)
                dst[i] = r->data[i];
            return 1;
        }
    }
    return 0;
}

int ProbeMenuCard(u32 *header, u32 *chipId)
{
    int ok;
    if (TryLockShared(menuLock, CARD_LOCK, 0))
        return -1;
    if (header) {
        ok = MenuRead(MENU_DUMMY, 0, 0, 0, 0) &&
             MenuRead(MENU_HEADER, 0, 0, header, BLOCK_SIZE / 4);
        if (ok && (!MenuRead(MENU_CHIP, 0, header[0x60 / 4], chipId, 1) ||
                   *chipId == 0xffffffff))
            *chipId = 0;
    } else {
        u32 id;
        ok = MenuRead(MENU_ID, 0, CARD_TIMING, &id, 1) &&
             id != 0 && id != 0xffffffff && id == CARD_ID;
    }
    UnlockCard(menuLock);
    return transportBusy ? -1 : ok;
}

/* Keep only the requested words, but require a complete transfer even for the tail. */
int ReadCardData(u32 offset, void *dst, int size)
{
    u32 *out = (u32 *)dst;
    if (size <= 0 || (size & 3) || offset + (u32)size < offset)
        return 0;
    while (size > 0) {
        int bytes = size < BLOCK_SIZE ? size : BLOCK_SIZE;
        if (!MenuRead(MENU_PAGE, offset, CARD_TIMING, out, bytes / 4))
            return 0;
        out += bytes / 4;
        offset += bytes;
        size -= bytes;
    }
    return 1;
}
#else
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
#endif
