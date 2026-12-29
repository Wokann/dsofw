#include "wl_driver_calls.h"
#include "wl_irq.h"

int SetWlPowerState(unsigned state);

void OnWlBeacon(void)
{
    struct WlLink *link = &WL_DEVICE->link;
    struct WlTransmit *tx = &WL_DEVICE->tx;
    unsigned i;

    WL_IF = 0x4000;
    switch (link->mode) {
    case 1: {
        u8 *time = (u8 *)WL_DEVICE->tx.slots[6].frame + 36 + link->vendorOffset;
        u32 now;
        u32 busy;

        /* Update both time bytes in the beacon vendor element.
         * 更新信标厂商字段内的两个时间字节。 */
        time = (u8 *)((u32)time + 8);
        now = WL_TIME;
        WriteWlByte(time, now);
        WriteWlByte(time + 1, now >> 8);
        if (link->powerSave == 1)
            WL_POST_BEACON = WL_DEVICE->settings.postBeacon + WL_POST_BEACON + 1;

        WL_DEVICE->txAllowedPeers = ~WL_DEVICE->powerSavePeers | WL_DEVICE->inactivePeers;
        busy = WL_TX_BUSY;
        if ((busy & 0x18) || (busy & 6) == 2) {
            WL_DEVICE->tx.flags &= ~2;
            ResetWlTxPair();
        } else {
            WL_DEVICE->tx.flags |= 2;
        }

        break;
    }
    case 2:
        if (link->busy)
            WL_POST_BEACON = WL_DEVICE->settings.postBeacon + WL_POST_BEACON + 1;
        else
            WL_POST_BEACON = 0xffff;

        /* fall through */
    case 3: {
        int wake;
        if (link->state != WL_ACTIVE) {
            wake = 1;
        } else {
            wake = 0;
            if (link->listenIntervalCopy == 1)
                wake = 1;
            if (link->powerOption) {
                if (link->dtimCount == 1 || (!link->dtimCount && link->dtimPeriod == 1))
                    wake = 1;
            }
        }
        if (wake)
            WL_POWER_TX |= 1;
        else
            WL_POWER_TX &= ~1;
        if (WL_CMD_COUNT > 10)
            WL_REGISTER(0x048) = 0;

        link->listenIntervalCopy--;
        if (!link->listenIntervalCopy)
            link->listenIntervalCopy = link->listenInterval;
        if (!link->dtimCount--)
            link->dtimCount = link->dtimPeriod - 1;
        /* Compare age in the same 16-bit domain as the queued timestamp.
         * 用入队时间戳的低 16 位计算经过的时间。 */
        for (i = 0; i < 2; i++) {
            struct WlTxSlot *slot = &tx->slots[i];
            if (slot->active) {
                struct WlTxFrame *frame = slot->source;
                if (!frame->header.status && (u16)(link->maintenanceTicks - frame->header.queuedAt) > link->lifetimeLimit) {
                    ResetWlTxSlot(i);
                    slot->frame[0] = 2;
                    ScheduleWlTask(0, WL_TX_COMPLETE);
                    WL_DEVICE->tx.expiredFrames++;
                }
            }
        }
        WL_TX_SET = 13;
        break;
    }
    }
}
