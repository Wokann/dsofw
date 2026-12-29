#include "wl_fragment.h"

#define RX_END ((u16 *)0x04805f60)

#define StartWlTx StartWlTxFromRing
#define StartWlGroupTx StartWlGroupTxFromRing
void StartWlTx(int channel);
void StartWlGroupTx(void);
void DrainWlRxRing(void);
struct WlRxFrame *ReadWlFrame(const u16 *src, unsigned length);

void CallWlRxError(u16 flags);

/* Both the IRQ handler and the receiver read fields across the ring boundary.
 * 中断和接收任务读取跨界字段时共用同一回绕规则。 */
u16 *WrapWlRxAddress(u16 *p)
{
    if (p >= RX_END)
        p = (u16 *)((u8 *)p - WL_DEVICE->link.rxRingBytes);
    return p;
}

void DrainWlRxRing(void);

struct WlRxFrame *ReadWlFrame(const u16 *src, unsigned length);
