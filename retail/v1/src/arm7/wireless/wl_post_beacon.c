#include "wl_irq.h"

void OnWlPostBeacon(void)
{
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    WL_IF = 0x2000;
    WL_TX_RESET = 13;
    if (WL_DEVICE->link.syncBeacon)
        WL_DEVICE->link.syncBeacon = 0;
    else if (WL_DEVICE->link.mode == 2 && WL_DEVICE->link.state != WL_ACTIVE)
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    struct WlLink *link = &WL_DEVICE->link;
    WL_IF = 0x2000;
    WL_TX_RESET = 13;
    if (link->syncBeacon == 1)
        link->syncBeacon = 2;
    else if (link->syncBeacon == 2)
        link->syncBeacon = 0;
    else if (link->mode == 2 && link->state != WL_ACTIVE)
#endif
        WL_REGISTER(0x048) = 0;
}

#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    /* Both RX counter flags share one acknowledgement. / 两个接收计数标志一并应答。 */
#endif
