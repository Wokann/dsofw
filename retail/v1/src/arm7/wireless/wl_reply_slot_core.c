#include "wl_irq.h"
#include "wl_fragment.h"

extern u16 WlTxResetMasks[6];

void CompleteWlTxSlot(unsigned channel);

void FinishWlReplySlot(struct WlTxSlot *slot);

void CompleteWlTxSlot(unsigned channel);

#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
int CheckWlReplySlot(struct WlTxSlot *slot)
{
    if (slot->active && (slot->frame[0] & 1) &&
        ((((u32)slot->frame & 0x3fff) >> 1) | 0x8000) != WL_REPLY2) {
        FinishWlReplySlot(slot);
        return 1;
    }
    return 0;
}
#endif
