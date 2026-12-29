#include "wl_fragment.h"

#if FW_REGION == INTL && FW_INTL_VERSION < 3
    void ReadWlRxData(u16 *dst, const volatile u16 *src, u32 bytes);
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
void CallWlRxData(u16 *dst, const volatile u16 *src, u32 bytes);
#define StartWlTx StartWlTxFromRing
#define StartWlGroupTx StartWlGroupTxFromRing
#endif
void StartWlTx(int channel);
void StartWlGroupTx(void);
void DrainWlRxRing(void);
struct WlRxFrame *ReadWlFrame(const u16 *src, unsigned length);

#if FW_REGION == INTL && FW_INTL_VERSION < 3
    #define CallWlRxError FlagWlError
    #define buffers (&WL_DEVICE->buffers)
    #define rxState (&WL_DEVICE->rx)
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    void CallWlRxError(u16 flags);

    /* Both the IRQ handler and the receiver read fields across the ring boundary.
     * 中断和接收任务读取跨界字段时共用同一回绕规则。 */
#endif

void DrainWlRxRing(void);

#if FW_REGION == INTL && FW_INTL_VERSION < 3
    #undef buffers
    #undef rxState
    #undef CallWlRxError
#endif

struct WlRxFrame *ReadWlFrame(const u16 *src, unsigned length)
{
    struct DriverMessage *message = AllocWlMessage(&WL_DEVICE->buffers.events, length + 34);
    struct WlRxFrame *frame;

    if (!message)
        return 0;
    frame = (struct WlRxFrame *)message->data;
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    ReadWlRxData((u16 *)&frame->rx, src, length + 12);
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    CallWlRxData((u16 *)&frame->rx, src, length + 12);
#endif
    frame->bodyLength = length - 24;
    frame->rx.info = (frame->rx.info & 0xff) | ((u16)(frame->rx.signal & 0xff) << 8);
    return frame;
}
