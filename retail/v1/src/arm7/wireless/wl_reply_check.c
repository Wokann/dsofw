#include "wl_irq.h"

#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    int CheckWlReplySlotVeneer(struct WlTxSlot *slot);
#endif

int CheckWlReplies(void)
{
    struct WlTransmit *tx = &WL_DEVICE->tx;

    /* Only finish the first reply no longer selected by hardware.
     * 每次仅处理第一个已不再被硬件选中的应答。 */
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    if (tx->slots[4].active && (tx->slots[4].frame[0] & 1) &&
        ((((u32)tx->slots[4].frame & 0x3fff) >> 1) | 0x8000) != WL_REPLY2) {
        FinishWlReplySlot(&tx->slots[4]);
        return 1;
    }
    if (tx->slots[5].active && (tx->slots[5].frame[0] & 1) &&
        ((((u32)tx->slots[5].frame & 0x3fff) >> 1) | 0x8000) != WL_REPLY2) {
        FinishWlReplySlot(&tx->slots[5]);
        return 1;
    }
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    if (CheckWlReplySlotVeneer(&tx->slots[4]))
        return 1;
    if (CheckWlReplySlotVeneer(&tx->slots[5]))
        return 1;
#endif

    return 0;
}
