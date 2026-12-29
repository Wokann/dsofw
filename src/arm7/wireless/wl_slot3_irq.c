#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    #define SetWlTimeoutUs SetWlSlot3Timeout
#endif

#include "wl_irq.h"

void OnWlSlot3End(int fromIrq)
{
    struct WlTransmit *tx = &WL_DEVICE->tx;

    WL_IF = 0x1000;
    if (!tx->slots[3].active)
        return;
    if ((WL_DEVICE->rxOptions & 0x10) && fromIrq) {
        u16 busy = WL_TX_BUSY;
        u16 status = WL_RF_STATUS;

        if ((status == 3 || status == 5) && !busy) {
            u16 mask;
            u32 count;
            volatile u16 *frame;
            frame = tx->slots[3].frame;
            /* One response interval per set bit. / 每个置位对应一个应答间隔。 */
            mask = frame[1];
            count = 0;
            while (mask) {
                count += mask & 1;
                mask >>= 1;
            }
            SetWlTimeoutUs((u16)(frame[5] * 4 + (count * (frame[18] + 10) + 192)), WlSlot3Timeout);
        #if FW_REGION == INTL && FW_INTL_VERSION < 3
            WL_DEVICE->link.slot3Timeouts++;
        #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
            WL_DEVICE->link.slot3Timeouts = 1 + WL_DEVICE->link.slot3Timeouts;
        #endif
            return;
        }
    }
    ScheduleWlTask(0, 16);
}
