#include "wl_device.h"

#define WL_TX_BEACON (*(volatile u16 *)0x04808080)
#define WL_TX_LOC3 (*(volatile u16 *)0x048080a8)

unsigned SelectWlTxRate(void);

void SendWlPsPoll(void)
{
    struct WlTxSlot *slot = &WL_DEVICE->tx.slots[2];

    /* An active poll only needs its retry field reset.
     * 已有轮询帧在发送时只重置重试字段。 */
    WL_DEVICE->tx.slots[2].starts++;
    if (slot->active) {
        slot->frame[2] = 0;
    } else {
        slot->active = 1;
        slot->frame[0] = 0;
        slot->frame[2] = 0;
        slot->frame[4] = SelectWlTxRate();
        WL_TX_LOC3 = 0x8000 | (u16)(((u32)slot->frame & 0x3fff) >> 1);
    }
}

void StartWlBeaconTx(void)
{
    struct WlTxSlot *slot = &WL_DEVICE->tx.slots[6];

    slot->active = 1;
    WL_TX_BEACON = 0x8000 | (((u32)slot->frame & 0x3fff) >> 1);
}

void StopWlBeaconTx(void)
{
    struct WlTxSlot *slot = &WL_DEVICE->tx.slots[6];

    WL_TX_BEACON = 0;
    slot->active = 0;
}
