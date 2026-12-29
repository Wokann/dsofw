#include "wl_irq.h"

void OnWlIrq11(void)
{
    WL_IF = 0x800;
}
