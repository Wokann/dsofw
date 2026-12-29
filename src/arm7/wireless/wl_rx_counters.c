#include "wl_irq.h"

#if FW_REGION == INTL && FW_INTL_VERSION < 3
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
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
/* Both RX counter flags share one acknowledgement. / 两个接收计数标志一并应答。 */
void OnWlRxCounters(void)
{
    CallWlCounters();
    WL_OVERFLOW = 0xffff;
    WL_IF = 0x30;
}
#endif
