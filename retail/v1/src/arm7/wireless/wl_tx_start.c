#include "wl_irq.h"

void OnWlTxStart(void)
{
#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    struct WlTransmit *tx = &WL_DEVICE->tx;
#endif

    WL_IF = 0x80;
    if (WL_DEVICE->rxOptions & 0x20) {
        u16 status = WL_RF_STATUS & 0xff;
        u16 addr = WL_RXTX_ADDR;
        if (status >= 3 && status <= 5 &&
        #if FW_REGION == INTL && FW_INTL_VERSION < 3
            addr >= (((u32)WL_DEVICE->tx.slots[4].frame >> 1) & 0xfff) &&
            addr <= (((u32)WL_DEVICE->tx.slots[2].frame >> 1) & 0xfff)) {
        #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
            addr >= (((u32)tx->slots[4].frame >> 1) & 0xfff) &&
            addr <= (((u32)tx->slots[2].frame >> 1) & 0xfff)) {
        #endif
            WL_CONTROL_244 |= 0x80;
            WL_CONTROL_244 &= ~0x80;
        }
    }
}
