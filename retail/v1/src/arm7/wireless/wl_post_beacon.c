#include "wl_irq.h"

void OnWlPostBeacon(void)
{
    WL_IF = 0x2000;
    WL_TX_RESET = 13;
    if (WL_DEVICE->link.syncBeacon)
        WL_DEVICE->link.syncBeacon = 0;
    else if (WL_DEVICE->link.mode == 2 && WL_DEVICE->link.state != WL_ACTIVE)
        WL_REGISTER(0x048) = 0;
}
