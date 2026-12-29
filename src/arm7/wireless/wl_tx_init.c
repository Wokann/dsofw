#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    #define BuildWlBeacon BuildWlBeaconVeneer
#endif

#include "wl_irq.h"

#define TX_BUFFER(offset) (WL_RAM + (offset) / 2)

void FinishWlDataTx(struct WlTxFrame *frame, int resume);
void FinishWlManagementTx(struct WlTxFrame *frame, int resume);
void FinishWlGroupTx(struct WlTxFrame *frame, int resume);
void CountWlDirectTx(volatile u16 *frame);
void ClearWlTxState(u32 value, void *dst, u32 size);
void ClearWlHostTemplate(u32 value, void *dst, u32 size);
void ClearWlClientTemplate(u32 value, void *dst, u32 size);
void ClearWlDirectTemplate(u32 value, void *dst, u32 size);
void CopyWlAddressPair(u16 *dst, const u16 *first, const u16 *second);
unsigned SelectWlTxRate(void);
void BuildWlBeacon(void);

/* The four bytes before each boundary detect a frame overrun.
 * 在每段缓冲区末尾放置四字节标记，供越界检查。 */
#define SET_GUARD(end) do { \
    (end)[-2] = 0xb6b8;     \
    (end)[-1] = 0x1d46;     \
} while (0)

void InitWlTxSlots(void)
{
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    volatile u32 zero = 0;
    ClearWlTxState(zero, &WL_DEVICE->tx, sizeof(WL_DEVICE->tx));
    WL_DEVICE->tx.slots[0].active = 0;
    WL_DEVICE->tx.slots[0].source = 0;
    WL_DEVICE->tx.slots[1].active = 0;
    WL_DEVICE->tx.slots[1].source = 0;
    WL_DEVICE->tx.slots[2].active = 0;
    WL_DEVICE->tx.slots[2].source = 0;
    WL_DEVICE->tx.field488 = 0xffff;
    WL_DEVICE->tx.pendingReply = 0xffff;

    /* Slot 2 carries group traffic in mode 1 and direct frames in the other modes.
     * 1 号模式用槽 2 发送组播帧，其他模式用它直接发送。 */
    switch (WL_DEVICE->link.mode) {

    case 0:
        WL_DEVICE->tx.slots[0].frame = TX_BUFFER(0x170);
        WL_DEVICE->tx.slots[1].frame = TX_BUFFER(0x28);
        WL_DEVICE->tx.slots[2].frame = TX_BUFFER(0x0);
        WL_DEVICE->tx.slots[0].complete = (RadioCallbackEntry)FinishWlDataTx;
        WL_DEVICE->tx.slots[1].complete = (RadioCallbackEntry)FinishWlManagementTx;
        WL_DEVICE->tx.slots[2].complete = (RadioCallbackEntry)CountWlDirectTx;
        SET_GUARD(TX_BUFFER(0x28));
        SET_GUARD(TX_BUFFER(0x170));
        SET_GUARD(TX_BUFFER(0x794));
        WL_TX_SET = 1;
        break;
    case 1:
        WL_DEVICE->tx.slots[0].frame = TX_BUFFER(0xa9c);
        WL_DEVICE->tx.slots[1].frame = TX_BUFFER(0x954);
        WL_DEVICE->tx.slots[2].frame = TX_BUFFER(0x330);
        WL_DEVICE->tx.slots[0].complete = (RadioCallbackEntry)FinishWlDataTx;
        WL_DEVICE->tx.slots[1].complete = (RadioCallbackEntry)FinishWlManagementTx;
        WL_DEVICE->tx.slots[2].complete = (RadioCallbackEntry)FinishWlGroupTx;
        WL_DEVICE->tx.slots[6].frame = TX_BUFFER(0x234);
        WL_DEVICE->tx.slots[3].frame = TX_BUFFER(0x0);
        SET_GUARD(TX_BUFFER(0x234));
        SET_GUARD(TX_BUFFER(0x330));
        SET_GUARD(TX_BUFFER(0x954));
        SET_GUARD(TX_BUFFER(0xa9c));
        SET_GUARD(TX_BUFFER(0x10c0));
        if (!WL_DEVICE->settings.privacyMode)
            WL_DEVICE->link.frameControl = 0x208;
        else
            WL_DEVICE->link.frameControl = 0x4208;
        {
            volatile u32 zero = 0;
            ClearWlHostTemplate(zero, &WL_DEVICE->txTemplate, sizeof(WL_DEVICE->txTemplate));
        }
        WL_DEVICE->txTemplate.rate = SelectWlTxRate();
        CopyWlAddressPair(WL_DEVICE->txTemplate.addr2, WL_DEVICE->settings.address, WL_DEVICE->link.bssid);
        WL_DEVICE->tx.slots[6].frame = TX_BUFFER(0x234);
        BuildWlBeacon();
        break;
    case 2:
        WL_DEVICE->tx.slots[0].frame = TX_BUFFER(0x5d0);
        WL_DEVICE->tx.slots[1].frame = TX_BUFFER(0x488);
        WL_DEVICE->tx.slots[2].frame = TX_BUFFER(0x460);
        WL_DEVICE->tx.slots[0].complete = (RadioCallbackEntry)FinishWlDataTx;
        WL_DEVICE->tx.slots[1].complete = (RadioCallbackEntry)FinishWlManagementTx;
        WL_DEVICE->tx.slots[2].complete = (RadioCallbackEntry)CountWlDirectTx;
        WL_DEVICE->tx.slots[4].frame = TX_BUFFER(0x0);
        WL_DEVICE->tx.slots[5].frame = TX_BUFFER(0x230);
        SET_GUARD(TX_BUFFER(0x230));
        SET_GUARD(TX_BUFFER(0x460));
        SET_GUARD(TX_BUFFER(0x488));
        SET_GUARD(TX_BUFFER(0x5d0));
        SET_GUARD(TX_BUFFER(0xbf4));
        if (!WL_DEVICE->settings.privacyMode)
            WL_DEVICE->link.frameControl = 0x108;
        else
            WL_DEVICE->link.frameControl = 0x4108;
        {
            volatile u32 zero = 0;
            ClearWlClientTemplate(zero, &WL_DEVICE->txTemplate, sizeof(WL_DEVICE->txTemplate));
        }
        WL_DEVICE->txTemplate.rate = SelectWlTxRate();
        CopyWlAddressPair(WL_DEVICE->txTemplate.addr2, WL_DEVICE->settings.address, WL_DEVICE->link.bssid);
        WL_TX_SET = 13;
        break;
    case 3:
        WL_DEVICE->tx.slots[0].frame = TX_BUFFER(0x170);
        WL_DEVICE->tx.slots[1].frame = TX_BUFFER(0x28);
        WL_DEVICE->tx.slots[2].frame = TX_BUFFER(0x0);
        WL_DEVICE->tx.slots[0].complete = (RadioCallbackEntry)FinishWlDataTx;
        WL_DEVICE->tx.slots[1].complete = (RadioCallbackEntry)FinishWlManagementTx;
        WL_DEVICE->tx.slots[2].complete = (RadioCallbackEntry)CountWlDirectTx;
        SET_GUARD(TX_BUFFER(0x28));
        SET_GUARD(TX_BUFFER(0x170));
        SET_GUARD(TX_BUFFER(0x794));
        if (!WL_DEVICE->settings.privacyMode)
            WL_DEVICE->link.frameControl = 0x108;
        else
            WL_DEVICE->link.frameControl = 0x4108;
        {
            volatile u32 zero = 0;
            ClearWlDirectTemplate(zero, &WL_DEVICE->txTemplate, sizeof(WL_DEVICE->txTemplate));
        }
        WL_DEVICE->txTemplate.rate = SelectWlTxRate();
        CopyWlAddressPair(WL_DEVICE->txTemplate.addr2, WL_DEVICE->settings.address, WL_DEVICE->link.bssid);
        WL_TX_SET = 13;
        break;
    }
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    struct WlDevice *dev = WL_DEVICE;
    struct WlTransmit *tx = &dev->tx;
    struct WlLink *link = &dev->link;
    struct WlSettings *settings = &dev->settings;
    volatile u32 zero = 0;
    ClearWlTxState(zero, tx, sizeof(*tx));
    dev->tx.slots[0].active = 0;
    tx->slots[0].source = 0;
    tx->slots[1].active = 0;
    tx->slots[1].source = 0;
    tx->slots[2].active = 0;
    tx->slots[2].source = 0;
    tx->field488 = 0xffff;
    tx->pendingReply = 0xffff;

    /* Slot 2 carries group traffic in mode 1 and direct frames in the other modes.
     * 1 号模式用槽 2 发送组播帧，其他模式用它直接发送。 */
    switch (link->mode) {

    case 0:
        tx->slots[0].frame = TX_BUFFER(0x170);
        tx->slots[1].frame = TX_BUFFER(0x28);
        tx->slots[2].frame = TX_BUFFER(0x0);
        tx->slots[0].complete = (RadioCallbackEntry)FinishWlDataTx;
        tx->slots[1].complete = (RadioCallbackEntry)FinishWlManagementTx;
        tx->slots[2].complete = (RadioCallbackEntry)CountWlDirectTx;
        SET_GUARD(TX_BUFFER(0x28));
        SET_GUARD(TX_BUFFER(0x170));
        SET_GUARD(TX_BUFFER(0x794));
        link->frameControl = 8;
        WL_TX_SET = 1;
        break;
    case 1:
        tx->slots[0].frame = TX_BUFFER(0xaa0);
        tx->slots[1].frame = TX_BUFFER(0x958);
        tx->slots[2].frame = TX_BUFFER(0x334);
        tx->slots[0].complete = (RadioCallbackEntry)FinishWlDataTx;
        tx->slots[1].complete = (RadioCallbackEntry)FinishWlManagementTx;
        tx->slots[2].complete = (RadioCallbackEntry)FinishWlGroupTx;
        tx->slots[6].frame = TX_BUFFER(0x238);
        tx->slots[3].frame = TX_BUFFER(0x0);
        SET_GUARD(TX_BUFFER(0x238));
        SET_GUARD(TX_BUFFER(0x334));
        SET_GUARD(TX_BUFFER(0x958));
        SET_GUARD(TX_BUFFER(0xaa0));
        SET_GUARD(TX_BUFFER(0x10c4));
        link->frameControl = 0x208;
        tx->slots[6].frame = TX_BUFFER(0x238);
        BuildWlBeacon();
        break;
    case 2:
        tx->slots[0].frame = TX_BUFFER(0x5d8);
        tx->slots[1].frame = TX_BUFFER(0x490);
        tx->slots[2].frame = TX_BUFFER(0x468);
        tx->slots[0].complete = (RadioCallbackEntry)FinishWlDataTx;
        tx->slots[1].complete = (RadioCallbackEntry)FinishWlManagementTx;
        tx->slots[2].complete = (RadioCallbackEntry)CountWlDirectTx;
        tx->slots[4].frame = TX_BUFFER(0x0);
        tx->slots[5].frame = TX_BUFFER(0x234);
        SET_GUARD(TX_BUFFER(0x234));
        SET_GUARD(TX_BUFFER(0x468));
        SET_GUARD(TX_BUFFER(0x490));
        SET_GUARD(TX_BUFFER(0x5d8));
        SET_GUARD(TX_BUFFER(0xbfc));
        link->frameControl = 0x108;
        WL_TX_SET = 13;
        break;
    case 3:
        tx->slots[0].frame = TX_BUFFER(0x170);
        tx->slots[1].frame = TX_BUFFER(0x28);
        tx->slots[2].frame = TX_BUFFER(0x0);
        tx->slots[0].complete = (RadioCallbackEntry)FinishWlDataTx;
        tx->slots[1].complete = (RadioCallbackEntry)FinishWlManagementTx;
        tx->slots[2].complete = (RadioCallbackEntry)CountWlDirectTx;
        SET_GUARD(TX_BUFFER(0x28));
        SET_GUARD(TX_BUFFER(0x170));
        SET_GUARD(TX_BUFFER(0x794));
        link->frameControl = 0x108;
        WL_TX_SET = 13;
        break;
    }
    if (settings->privacyMode)
        link->frameControl = link->frameControl | 0x4000;
#endif
}
