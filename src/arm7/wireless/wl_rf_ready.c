#include "wl_irq.h"

void StopWlActivity(void);

void WaitWlRfReady(void)
{
    unsigned timeout;
    /* Bound the wait even when the RF ready bit stays low.
     * 即使射频状态位没有置位，也只等待有限次数。 */
    for (timeout = 4000; timeout; timeout--) {
        if (WL_RF_PINS & 0x80)
            break;
    }
}

void StopWlActivity(void);
