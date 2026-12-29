#include "wl_fragment.h"

void StartWlTx(int channel);
void StartWlGroupTx(void);
void RequestWlTxPowerDown(void);
void DrainWlRxRing(void);
struct WlRxFrame *ReadWlFrame(const u16 *src, unsigned length);

#define CallWlRxError FlagWlError
#define buffers (&WL_DEVICE->buffers)
#define rxState (&WL_DEVICE->rx)

void DrainWlRxRing(void);

#undef buffers
#undef rxState
#undef CallWlRxError

void FinishWlTxSlot3(void)
{
    struct WlTransmit *tx = &WL_DEVICE->tx;

    u16 attempts;
    if (tx->reply->batch.failed != tx->slots[3].frame[1])
        DrainWlRxRing();
    attempts = tx->slots[3].frame[2] & 0xff;
    if (attempts)
        WL_DEVICE->counters[25] += attempts;
    else
        WL_DEVICE->counters[25]++;
    tx->slots[3].completions++;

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
