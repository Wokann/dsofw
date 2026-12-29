#include "timer.h"

struct VCountAlarm;
u16 VCountInitialized;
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
}
