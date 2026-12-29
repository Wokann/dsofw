#include "wl_device.h"

#define WL_MODE_RST (*(volatile u16 *)0x04808004)
#define WL_RF_STATUS (*(volatile u16 *)0x04808214)

void BuildWlBeacon(void);
void BuildWlPsPoll(u16 associationId);
void CopyWlTxFrame(volatile u16 *frame, const struct DriverMessage *message);

static int RepairWlTxGuard(struct WlTxSlot *slot)
{
    /* Check the two halfwords just before the transmit header.
     * 检查发送头之前的两个半字。 */
    volatile u16 *guard = slot->frame - 2;

    if (guard[0] != 0xb6b8 || guard[1] != 0x1d46) {
        volatile u16 *data;

        slot->frame[5] = 1;
        guard[0] = 0xb6b8;
        guard[1] = 0x1d46;
        data = slot->frame + 6;
        data[0] = 0xb6b8;
        data[1] = 0x1d46;
        WL_DEVICE->link.damagedSlots++;
        return 1;
    }
    return 0;
}

static void StopWlMac(void)
{
    int left;

    WL_MODE_RST = 0;
    for (left = 16; left; left--) {
        u16 status = WL_RF_STATUS;
        if (status == 0 || status == 9)
            break;
    }
}

static void RestoreWlTxSlot(struct WlTxSlot *slot)
{
    if (slot->active) {
        StopWlMac();
        CopyWlTxFrame(slot->frame, (struct DriverMessage *)slot->source - 1);
    #if FW_REGION == INTL && FW_INTL_VERSION < 3
        WL_DEVICE->link.rebuiltFrames++;
    #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
        WL_DEVICE->link.rebuiltFrames = 1 + WL_DEVICE->link.rebuiltFrames;
    #endif
    }
}

void CheckWlTxBuffers(void)
{
#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    struct WlLink *link = &WL_DEVICE->link;
#endif
    struct WlTxSlot *slots = WL_DEVICE->tx.slots;

    switch (WL_DEVICE->link.mode) {
    case 1:
        if (RepairWlTxGuard(&slots[6])) {
            StopWlMac();
            BuildWlBeacon();
        }
        if (RepairWlTxGuard(&slots[2]))
            RestoreWlTxSlot(&slots[2]);
        break;
    case 2:
        RepairWlTxGuard(&slots[5]);
        if (RepairWlTxGuard(&slots[2])) {
            if (slots[2].active)
                StopWlMac();

        #if FW_REGION == INTL && FW_INTL_VERSION < 3
            BuildWlPsPoll(WL_DEVICE->link.associationId);
            WL_DEVICE->link.rebuiltFrames++;
        #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
            BuildWlPsPoll(link->associationId);
            link->rebuiltFrames = link->rebuiltFrames + 1;
        #endif
        }
        break;
    case 3:
        break;
    }
    if (RepairWlTxGuard(&slots[1]))
        RestoreWlTxSlot(&slots[1]);
    if (RepairWlTxGuard(&slots[0]))
        RestoreWlTxSlot(&slots[0]);
    if (!WL_MODE_RST)
        WL_MODE_RST = 1;
}
