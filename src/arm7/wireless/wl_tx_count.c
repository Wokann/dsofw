#include "wl_irq.h"

void OnWlTxCount(void)
{
    u32 i;

    WL_IF = 8;
    if (WL_DEVICE->settings.option4 && !(WL_RF_PINS & 1))
        WL_CONTROL_290 ^= 1;
    if (WL_DEVICE->rxOptions & 8) {
    #if FW_REGION == INTL && FW_INTL_VERSION < 3
        for (i = 0; i < 3; i++) {
            if (WL_DEVICE->tx.slots[i].active) {
                volatile u16 *frame = WL_DEVICE->tx.slots[i].frame;
                if ((frame[6] & 0x4000) && (u16)(frame[2] & 255)) {
    #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
        struct WlLink *link = &WL_DEVICE->link;
        struct WlTransmit *tx = &WL_DEVICE->tx;
        for (i = 0; i < 3; i++) {
            if (tx->slots[i].active) {
                volatile u16 *frame = tx->slots[i].frame;
                if ((frame[6] & 0x4000) && (frame[2] & 255)) {
    #endif
                    volatile u16 *tail = (volatile u16 *)(((u32)(frame + 6) + frame[5] - 7) & ~1);
                    if (!tail[0] && !tail[1]) {
                        frame[2] = 0;
                        WL_WEP_CNT = 0;
                        WL_WEP_CNT = 0x8000;
                    #if FW_REGION == INTL && FW_INTL_VERSION < 3
                        WL_DEVICE->link.frameResets++;
                    #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
                        link->frameResets = link->frameResets + 1;
                    #endif
                    }
                }
            }
        }
    }
}
