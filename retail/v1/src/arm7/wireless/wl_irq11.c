#include "wl_irq.h"

void OnWlIrq11(void)
{
    WL_IF = 0x800;
}

#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    /* Both RX counter flags share one acknowledgement. / 两个接收计数标志一并应答。 */
#endif
