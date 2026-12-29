#include "wl_fragment.h"

#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    #define StartWlTx StartWlTxFromRing
    #define StartWlGroupTx StartWlGroupTxFromRing
#endif
void StartWlTx(int channel);
void StartWlGroupTx(void);
void RequestWlTxPowerDown(void);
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

void FinishWlTxSlot3(void)
{
    struct WlTransmit *tx = &WL_DEVICE->tx;

#if FW_REGION == INTL && FW_INTL_VERSION < 3
    u16 attempts;
    if (tx->reply->batch.failed != tx->slots[3].frame[1])
        DrainWlRxRing();
    attempts = tx->slots[3].frame[2] & 0xff;
    if (attempts)
        WL_DEVICE->counters[25] += attempts;
    else
        WL_DEVICE->counters[25]++;
    tx->slots[3].completions++;
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    unsigned attempts;

    /* Ignore a completion after the slot was released. / 槽已释放时忽略完成通知。 */
    if (!tx->slots[3].active)
        return;
    if (tx->reply->batch.failed != tx->slots[3].frame[1])
        DrainWlRxRing();
    attempts = tx->slots[3].frame[2] & 0xff;
    if (attempts)
        WL_DEVICE->counters[25] = (int)WL_DEVICE->counters[25] + attempts;
    else
        WL_DEVICE->counters[25] = (int)WL_DEVICE->counters[25] + 1u;
    tx->slots[3].completions = tx->slots[3].completions + 1;
#endif

    /* Compare the unreceived software mask with the hardware's remaining peers.
     * 软件未收齐的节点与硬件剩余节点取异或，交给上层处理。 */
    tx->reply->batch.disconnected = tx->reply->batch.failed ^ tx->slots[3].frame[1];
    tx->lastTxMask = tx->reply->batch.failed;
    tx->slots[3].active = 0;
    if (WL_DEVICE->link.txPowerDownRequested)
        RequestWlTxPowerDown();
    SendWlReply(&WL_DEVICE->buffers.events, &tx->reply->message);
}

struct WlRxFrame *ReadWlFrame(const u16 *src, unsigned length);
