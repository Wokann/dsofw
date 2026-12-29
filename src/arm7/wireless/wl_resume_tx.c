#include "wl_fragment.h"

#define LISTEN_COUNT (*(volatile u16 *)0x04808088)
#define TXREQ_SET (*(volatile u16 *)0x048080ae)

#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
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

void ResumeWlTx(void)
{
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    #define txBuffers (&WL_DEVICE->buffers)
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    struct WlBuffers *txBuffers = &WL_DEVICE->buffers;
#endif
    if (!LISTEN_COUNT && txBuffers->queues[2].count) {
        TXREQ_SET = 8;
        StartWlGroupTx();
    } else {
        if (!(WL_DEVICE->powerSavePeers & ~WL_DEVICE->inactivePeers)) {
            TXREQ_SET = 8;
            if (txBuffers->queues[2].count)
                StartWlGroupTx();
        }
        TXREQ_SET = 5;
        if (txBuffers->queues[1].count)
            StartWlTx(1);
        if (txBuffers->queues[0].count)
            StartWlTx(0);
    }
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    #undef txBuffers
#endif
}

struct WlRxFrame *ReadWlFrame(const u16 *src, unsigned length);
