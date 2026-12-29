#include "wl_irq.h"

#if FW_REGION == INTL && FW_INTL_VERSION < 3
volatile u16 *WrapWlRxPointer(volatile u16 *ptr)
{
    if ((u32)ptr >= 0x04805f60)
        ptr = (volatile u16 *)((u32)ptr - WL_DEVICE->link.rxRingBytes);
    return ptr;
}
#endif

void ApplyWlReply(void)
{
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    if (WL_DEVICE->tx.pendingReply != 0xffff) {
        u16 prev = WL_REPLY1;
        WL_REPLY1 = WL_DEVICE->tx.pendingReply;
        WL_RX_CNT |= 0x80;
        WL_REPLY1 = prev;
        WL_DEVICE->tx.pendingReply = 0xffff;
    }
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    struct WlTransmit *tx = &WL_DEVICE->tx;

    if (tx->pendingReply != 0xffff) {
        u16 prev = WL_REPLY1;
        WL_REPLY1 = tx->pendingReply;
        WL_RX_CNT |= 0x80;
        WL_REPLY1 = prev;
        tx->pendingReply = 0xffff;
    }
#endif
}
