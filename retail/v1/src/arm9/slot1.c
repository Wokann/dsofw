#include "types.h"
#include "boot_launch.h"
#include "bus_lock.h"

#define AUX_CONTROL_HIGH (*(volatile u8 *)0x040001a1)
#define ROM_CONTROL (*(volatile u32 *)0x040001a4)
#define CARD_COMMAND ((volatile u8 *)0x040001a8)
#define CARD_DATA (*(volatile u32 *)0x04100010)
#define CARD_ID (*(const u32 *)0x027ff800)
#define CARD_TIMING (*(const u32 *)0x027ffe60)
#define DATA_READY 0x00800000UL
#define BUSY 0x80000000UL
#define BLOCK_SIZE 0x200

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
    } while (status & BUSY);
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
