#include "wl_irq.h"

#define WL_RAM_BASE 0x04804000
#define WL_RX_GAP WL_REGISTER(0x062)

void ClearWlRxState(u32 value, void *dst, u32 bytes);
int DivideWlRxAddress(int address, int unit);

void InitWlRxRing(void)
{
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    volatile u32 zero = 0;
    ClearWlRxState(zero, &WL_DEVICE->rx.lastPollSequence, sizeof(WL_DEVICE->fragments) + 8);
    WL_RX_CNT = 0x8000;
    /* The ring bounds use byte addresses, the cursors count halfwords.
     * 环形缓冲区边界以字节计，读写游标以半字计。 */
    switch (WL_DEVICE->link.mode) {
    case 0:
        WL_RX_BEGIN = 0x4794;
        WL_RX_WRITE_ADDR = 0x3ca;
        WL_DEVICE->link.rxRingBytes = 0x17cc;
        break;
    case 1:
        WL_RX_BEGIN = 0x50c0;
        WL_RX_WRITE_ADDR = 0x860;
        WL_DEVICE->link.rxRingBytes = 0xea0;
        break;
    case 2:
        WL_RX_BEGIN = 0x4bf4;
        WL_RX_WRITE_ADDR = 0x5fa;
        WL_DEVICE->link.rxRingBytes = 0x136c;
        break;
    case 3:
        WL_RX_BEGIN = 0x4794;
        WL_RX_WRITE_ADDR = 0x3ca;
        WL_DEVICE->link.rxRingBytes = 0x17cc;
        break;
    }
    WL_RX_END = 0x5f60;
    WL_RX_READ = DivideWlRxAddress(WL_RX_BEGIN & 0x3fff, 2);
    WL_DEVICE->rx.rxEnd = WL_RX_READ;
    WL_RX_GAP = 0x5f5e;
    WL_RX_CNT = 0x8001;
    WL_DEVICE->rx.lastPollSequence = 0xffff;
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    struct WlLink *link = &WL_DEVICE->link;
    struct WlRxState *rx = &WL_DEVICE->rx;
    u16 start;
    volatile u32 zero = 0;

    ClearWlRxState(zero, rx, sizeof(*rx) + sizeof(WL_DEVICE->fragments));
    WL_RX_CNT = 0x8000;
    /* The start offset is in bytes, both cursors in halfwords. The switch covers modes 0–3.
     * 起点按字节计，两个游标按半字计。这里按模式 0–3 设置起点。 */
    switch (WL_DEVICE->link.mode) {
    case 0:
        start = 0x794;
        break;
    case 1:
        start = 0x10c4;
        break;
    case 2:
        start = 0xbfc;
        break;
    case 3:
        start = 0x794;
        break;
    }
    WL_RX_BEGIN = WL_RAM_BASE + start;
    WL_RX_WRITE_ADDR = start >> 1;
    WL_RX_END = 0x5f60;
    WL_RX_READ = start >> 1;
    rx->rxEnd = start >> 1;
    rx->lastPollSequence = 0xffff;
    link->rxRingBytes = 0x1f60 - start;
    WL_RX_GAP = 0x5f5e;
    WL_RX_CNT = 0x8001;
#endif
}
