#include "wl_irq.h"

void OnWlTxStart(void)
{

    WL_IF = 0x80;
    if (WL_DEVICE->rxOptions & 0x20) {
        u16 status = WL_RF_STATUS & 0xff;
        u16 addr = WL_RXTX_ADDR;
        if (status >= 3 && status <= 5 &&
            addr >= (((u32)WL_DEVICE->tx.slots[4].frame >> 1) & 0xfff) &&
            addr <= (((u32)WL_DEVICE->tx.slots[2].frame >> 1) & 0xfff)) {
            WL_CONTROL_244 |= 0x80;
            WL_CONTROL_244 &= ~0x80;
        }
    }
}
