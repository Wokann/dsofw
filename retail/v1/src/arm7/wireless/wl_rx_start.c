#include "wl_irq.h"

void OnWlRxStart(void)
{
    u16 progress;
    volatile u16 *p;
    u32 i;
    u32 start;
    u32 cursor;

    WL_IF = 0x40;
    if (!(WL_DEVICE->rxOptions & 0x20))
        return;
    if (WL_DEVICE->tx.pendingReply != 0xffff)
        return;
    if ((WL_RF_PINS & 3) != 3)
        return;
    if (WL_RXTX_ADDR < (int)(((u32)WL_RX_BEGIN >> 1) & 0xfff))
        return;

    cursor = WL_RX_WRITE;
    p = WL_RAM + cursor;
    p = WrapWlRxPointer(p + 4);
    p = WrapWlRxPointer(p + 2);
    if ((*p & 0xe7ff) != 0x228)
        return;
    p = WrapWlRxPointer(p + 1);
    /* Both deadlines use the same wrapping 16-bit clock.
     * 两次等待共用起点，按 16 位计时器回绕计算经过时间。 */
    start = WL_US_LOW - 0x10000;

    for (;;) {
        progress = WL_RXTX_ADDR - cursor;
        if (progress & 0x8000)
            progress += (u32)WL_DEVICE->link.rxRingBytes >> 1;
        if (progress > 14)
            break;
        if ((u16)(WL_US_LOW - start) > 64)
            return;
    }
    p += 4;
    for (i = 0; i < 3; i++) {
        p = WrapWlRxPointer(p);
        if (*p++ != WL_DEVICE->link.bssid[i])
            return;
    }
    p += 5;
    p = WrapWlRxPointer(p);
    for (;;) {
        progress = WL_RXTX_ADDR - cursor;
        if (progress & 0x8000)
            progress += (u32)WL_DEVICE->link.rxRingBytes >> 1;
        if (progress > 20)
            break;
        if ((u16)(WL_US_LOW - start) > 112)
            return;
    }
    /* Leave the reply alone when this station is in the mask.
     * 应答掩码包含本站时，保留原有应答。 */
    if (*p & WL_DEVICE->tx.associationMask)
        return;
    WL_DEVICE->tx.pendingReply = WL_REPLY2;
    WL_TX_BUF_RESET = 0x40;
    WL_DEVICE->link.replyRestarts++;

    while ((WL_RF_PINS & 3) == 3) {}
    WL_CONTROL_244 |= 0x40;
    WL_CONTROL_244 &= ~0x40;
    WL_CONTROL_228 = 8;
    WL_CONTROL_228 = 0;
    ApplyWlReply();
}
