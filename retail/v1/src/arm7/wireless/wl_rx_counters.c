#include "wl_irq.h"

void OnWlRxIncrement(void)
{
    AccumulateWlCounters();
    WL_OVERFLOW = 0xffff;
    WL_IF = 0x20;
}

void OnWlRxOverflow(void)
{
    AccumulateWlCounters();
    WL_OVERFLOW = 0xffff;
    WL_IF = 0x10;
}
