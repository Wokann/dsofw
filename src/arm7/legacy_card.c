#ifdef EXTEND_HOTPLUG
#include "boot_transfer.h"
#include "bus_lock.h"
#include "legacy_slot1.h"

#define AUX_SPI_CONTROL (*(volatile u16 *)0x040001a0)
#define AUX_SPI_DATA (*(volatile u16 *)0x040001a2)
#define CARD_ROM (*(volatile u32 *)0x040001a4)
#define CARD_CMD ((volatile u8 *)0x040001a8)
#define CARD_FIFO ((volatile u32 *)0x04100010)
#define CARD_BUSY 0x80000000UL
#define CARD_DATA_READY 0x00800000UL

/* The menu only checks the MK2/MK3/DSLink signature. Opening the card
 * and reading its image require explicit selection. / 菜单仅识别，选中才装载。 */
static u16 legacyOwner;
static u16 previousAuxControl;

static int LegacySpiByte(u16 value, u16 *result)
{
    unsigned wait = 0x10000;
    AUX_SPI_DATA = value;
    while ((AUX_SPI_CONTROL & 0x80) && --wait) {}
    if (!wait)
        return 0;
    *result = AUX_SPI_DATA;
    return 1;
}

static void ResetLegacyCard(void)
{
    u16 response;
    CARD_ROM = 0;
    AUX_SPI_CONTROL = 0;
    AUX_SPI_CONTROL = 0xa040;
    (void)LegacySpiByte(0xf0, &response);
    AUX_SPI_CONTROL = 0;
    legacyOwner = 0;
}

static int LegacyCardPage(u32 offset, volatile u32 *dst)
{
    unsigned seen = 0, timeout = 0x80000;
    if (!legacyOwner || legacyOwner != CARD_LOCK->owner || offset >= LEGACY_LIMIT ||
        !(EXMEMCNT & SLOT1_ARM7) ||
        (offset & 0x1ff) || (CARD_ROM & CARD_BUSY))
        return 0;
    AUX_SPI_CONTROL = 0x8000;
    CARD_CMD[0] = 0xa4;
    CARD_CMD[1] = 0;
    CARD_CMD[2] = offset >> 16;
    CARD_CMD[3] = offset >> 8;
    CARD_CMD[4] = 0;
    CARD_CMD[5] = CARD_CMD[6] = CARD_CMD[7] = 0;
    CARD_ROM = 0xa9000000;
    while (timeout--) {
        u32 status = CARD_ROM;
        if (status & CARD_DATA_READY) {
            u32 word = *CARD_FIFO;
            if (seen < 128)
                dst[seen] = word;
            ++seen;
        }
        if (!(status & CARD_BUSY))
            return seen == 128;
    }
    CARD_ROM = 0;
    return 0;
}

int BeginLegacyCard(volatile u32 *header)
{
    u16 response;
    if (legacyOwner || !(EXMEMCNT & SLOT1_ARM7) || (CARD_ROM & CARD_BUSY) ||
        (AUX_SPI_CONTROL & 0x80))
        return 0;
    previousAuxControl = AUX_SPI_CONTROL;
    AUX_SPI_CONTROL = 0xa040;
    if (!LegacySpiByte(0xf2, &response) ||
        !LegacySpiByte(response, &response) || response != 0x32)
        goto not_target;
    if (!LegacySpiByte(response, &response) || response != 0x10)
        goto not_target;
    AUX_SPI_CONTROL = 0;
    if (!header) {
        AUX_SPI_CONTROL = previousAuxControl;
        return 1;
    }
    AUX_SPI_CONTROL = 0xa040;
    if (!LegacySpiByte(0xf1, &response))
        goto fail;
    AUX_SPI_CONTROL = 0;
    legacyOwner = CARD_LOCK->owner;
    if (LegacyCardPage(0, header))
        return 1;
fail:
    ResetLegacyCard();
    AUX_SPI_CONTROL = previousAuxControl;
    return 0;
not_target:
    /* A non-target cart never receives F0 after an F2 signature miss.
     * 非目标卡响应不匹配时，不再发送复位用的私有 F0。 */
    AUX_SPI_CONTROL = 0;
    AUX_SPI_CONTROL = previousAuxControl;
    return 0;
}

/* Channel 2 keeps its original small boot commands. A ticket identifies
 * exactly one pending accessory read. / 频道 2 保留原启动命令，按编号接收读卡请求。 */
void ReceiveLegacyRequest(u32 tag, u32 data, int error)
{
    volatile struct LegacyRequest *r = LEGACY_IO;
    int ok = 0;

    if ((data & 0x03000000) != LEGACY_TAG) {
        ReceiveBootRequest(tag, data, error);
        return;
    }
    if (error || r->ticket != (data & ~LEGACY_DRAIN))
        return;
    /* FIFO order puts this after any read still in progress. Never replay it.
     * 撤销消息排在旧读取之后，处理时不重发读卡命令。 */
    if (data & LEGACY_DRAIN) {
        if (r->result == CardReply(data & ~LEGACY_DRAIN, LEGACY_DRAINED))
            return;
        if (legacyOwner && legacyOwner == r->owner) {
            if (CARD_LOCK->owner == legacyOwner && (EXMEMCNT & SLOT1_ARM7)) {
                ResetLegacyCard();
                AUX_SPI_CONTROL = previousAuxControl;
            }
            legacyOwner = 0;
        }
        r->result = CardReply(data & ~LEGACY_DRAIN, LEGACY_DRAINED);
        return;
    }
    if (r->result != LEGACY_PENDING)
        return;
    if (r->owner && CARD_LOCK->owner == r->owner && (EXMEMCNT & SLOT1_ARM7) &&
        BOOT_SHARED->arm7State == WAIT_REQUEST &&
        !(BOOT_FLAGS & (BOOT_REQUEST | BOOT_HAS_SLOT1 | BOOT_SLOT1_READY))) {
        if (r->op == LEGACY_OPEN) {
            ok = BeginLegacyCard(r->page);
        } else if (legacyOwner == r->owner) {
            if (r->op == LEGACY_PAGE) {
                ok = LegacyCardPage(r->offset, r->page);
            } else if (r->op == LEGACY_CLOSE) {
                AUX_SPI_CONTROL = 0;
                AUX_SPI_CONTROL = previousAuxControl;
                legacyOwner = 0;
                ok = 1;
            }
        }
    }
    r->result = CardReply(data, ok ? LEGACY_OK : LEGACY_FAILED);
}
#endif
