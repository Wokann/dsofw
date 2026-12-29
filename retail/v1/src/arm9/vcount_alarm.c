#include "timer.h"

struct VCountAlarm;
u16 VCountInitialized;
#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    u32 VCountState1;
    u32 VCountState0;
#endif
struct {
    struct VCountAlarm *head, *tail;
} VCountQueue;


void InitVCountAlarms(void)
{
    if (VCountInitialized)
        return;
    VCountInitialized = 1;
    VCountQueue.head = 0;
    VCountQueue.tail = 0;
    Arm9DisableIrqs(IRQ_VCOUNT);
#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    VCountState1 = 0;
    VCountState0 = 0;
#endif
}
