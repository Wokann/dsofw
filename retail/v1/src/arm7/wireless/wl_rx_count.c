#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    #define CheckWlTxBuffers CheckWlTxBuffersVeneer
#endif

#include "wl_irq.h"

void OnWlRxCount(void)
{
#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    struct WlRxState *rx = &WL_DEVICE->rx;
    struct WlTransmit *tx = &WL_DEVICE->tx;
#endif
    u32 flags;

    WL_IF = 4;
    flags = WL_RX_INC;
    if ((WL_DEVICE->rxOptions & 8) && (flags & 0x400)) {
    #if FW_REGION == INTL && FW_INTL_VERSION < 3
        struct WlTransmit *tx = &WL_DEVICE->tx;
    #endif
        u32 requests = WL_TX_REQUESTS;

        /* Defer the reset while an active slot or the radio is busy.
         * 发送槽或射频电路忙时，暂缓复位。 */
        if (!((requests & 1) && tx->slots[0].active) &&
            !((requests & 4) && tx->slots[1].active) &&
            !((requests & 8) && tx->slots[2].active) && !(WL_RF_PINS & 1)) {
            WL_WEP_CNT = 0;
            WL_WEP_CNT = 0x8000;

    #if FW_REGION == INTL && FW_INTL_VERSION < 3
            WL_DEVICE->rx.deferredResets = 0;
        } else if (WL_DEVICE->rx.deferredResets++ > 12) {
            WL_DEVICE->rx.deferredResets = 0;
            WL_WEP_CNT = 0;
            WL_WEP_CNT = 0x8000;
            WL_DEVICE->link.frameResets++;
    #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
            rx->deferredResets = 0;
        } else {
            u16 resets = rx->deferredResets;
            rx->deferredResets = resets + 1;
            if (resets > 12) {
                rx->deferredResets = 0;
                WL_WEP_CNT = 0;
                WL_WEP_CNT = 0x8000;
                WL_DEVICE->link.frameResets = 1 + WL_DEVICE->link.frameResets;
            }
    #endif
        }
    }
    if ((WL_DEVICE->rxOptions & 1) && (flags & 0x60)) {
        int cursor = WL_RX_WRITE;
        if (cursor >= DivideWlRxEnd(WL_RX_END - 0x4000, 2) ||
            cursor < DivideWlRxBegin(WL_RX_BEGIN - 0x4000, 2)) {
            WL_RX_WRITE_ADDR = WL_RX_READ;
            WL_RX_CNT = 0x8001;
        #if FW_REGION == INTL && FW_INTL_VERSION < 3
            WL_DEVICE->tx.cursorResets++;
        #endif
        }
        CheckWlTxBuffers();
    }
}
