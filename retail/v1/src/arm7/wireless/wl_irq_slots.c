#include "wl_irq.h"

volatile u16 *WrapWlRxPointer(volatile u16 *ptr)
{
    if ((u32)ptr >= 0x04805f60)
        ptr = (volatile u16 *)((u32)ptr - WL_DEVICE->link.rxRingBytes);
    return ptr;
}

void ApplyWlReply(void)
{
    if (WL_DEVICE->tx.pendingReply != 0xffff) {
        u16 prev = WL_REPLY1;
        WL_REPLY1 = WL_DEVICE->tx.pendingReply;
        WL_RX_CNT |= 0x80;
        WL_REPLY1 = prev;
        WL_DEVICE->tx.pendingReply = 0xffff;
    }
}
