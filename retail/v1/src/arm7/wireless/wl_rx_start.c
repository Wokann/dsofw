#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    #define ApplyWlReply ApplyWlReplyVeneer
#endif

#include "wl_irq.h"

#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
u16 *WrapWlRxAddress(u16 *p);
#define WrapWlRxPointer(p) WrapWlRxAddress((u16 *)(p))
#endif

void OnWlRxStart(void)
{
#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    struct WlLink *link = &WL_DEVICE->link;
    struct WlTransmit *tx = &WL_DEVICE->tx;
#endif
    u16 progress;
    volatile u16 *p;
    u32 i;
    u32 start;
    u32 cursor;

    WL_IF = 0x40;
    if (!(WL_DEVICE->rxOptions & 0x20))
        return;
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    if (WL_DEVICE->tx.pendingReply != 0xffff)
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    if (tx->pendingReply != 0xffff)
#endif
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
        #if FW_REGION == INTL && FW_INTL_VERSION < 3
            progress += (u32)WL_DEVICE->link.rxRingBytes >> 1;
        #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
            progress += (u32)link->rxRingBytes >> 1;
        #endif
        if (progress > 14)
            break;
        if ((u16)(WL_US_LOW - start) > 64)
            return;
    }
    p += 4;
    for (i = 0; i < 3; i++) {
        p = WrapWlRxPointer(p);
    #if FW_REGION == INTL && FW_INTL_VERSION < 3
        if (*p++ != WL_DEVICE->link.bssid[i])
    #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
        if (*p++ != link->bssid[i])
    #endif
            return;
    }
    p += 5;
    p = WrapWlRxPointer(p);
    for (;;) {
        progress = WL_RXTX_ADDR - cursor;
        if (progress & 0x8000)
        #if FW_REGION == INTL && FW_INTL_VERSION < 3
            progress += (u32)WL_DEVICE->link.rxRingBytes >> 1;
        #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
            progress += (u32)link->rxRingBytes >> 1;
        #endif
        if (progress > 20)
            break;
        if ((u16)(WL_US_LOW - start) > 112)
            return;
    }
    /* Leave the reply alone when this station is in the mask.
     * 应答掩码包含本站时，保留原有应答。 */
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    if (*p & WL_DEVICE->tx.associationMask)
        return;
    WL_DEVICE->tx.pendingReply = WL_REPLY2;
    WL_TX_BUF_RESET = 0x40;
    WL_DEVICE->link.replyRestarts++;
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    if (*p & tx->associationMask)
        return;
    tx->pendingReply = WL_REPLY2;
    WL_TX_BUF_RESET = 0x40;
    link->replyRestarts = link->replyRestarts + 1;
#endif

    while ((WL_RF_PINS & 3) == 3) {}
    WL_CONTROL_244 |= 0x40;
    WL_CONTROL_244 &= ~0x40;
    WL_CONTROL_228 = 8;
    WL_CONTROL_228 = 0;
    ApplyWlReply();
}
