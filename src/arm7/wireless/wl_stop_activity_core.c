#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    #define CancelAllWlTx CancelAllWlTxFromStop
    #define ResetWlBuffers ResetWlBuffersFromStop
    #define StopWlBeaconTx StopWlBeaconTxFromStop
    #define StopWlMaintenance StopWlMaintenanceFromStop
#endif

#include "wl_driver_calls.h"
#include "wl_irq.h"

void ChangeWlState(u16 state);
void StopWlMaintenance(void);
void StopWlBeaconTx(void);
void CancelAllWlTx(void);
void ResetWlBuffers(void);
void StopWlActivity(void);

void StopWlActivity(void)
{
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    StopWlMaintenance();
    ChangeWlState(WL_READY);
    WL_DEVICE->link.gameInfoChanged = 0;
    WL_DEVICE->link.busy = 0;
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    struct WlLink *link = &WL_DEVICE->link;

    StopWlMaintenance();
    CancelWlTimeout();
    ChangeWlState(WL_READY);
    link->gameInfoChanged = 0;
    link->busy = 0;
#endif

    WL_IE = 0;
    WL_MODE_RESET = 0;
    WL_US_COMPARE_ENABLE = 0;
    WL_US_COUNT_ENABLE = 0;
    WL_TX_STAT_CNT = 0;
    WL_CONTROL_00A = 0;
    /* Only the host has a periodic beacon to cancel.
     * 只有主机模式需要停止周期信标。 */
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    switch (WL_DEVICE->link.mode) {
    case 0:
        break;
    case 1:
        StopWlBeaconTx();
        break;
    case 2:
    case 3:
    case 4:
        break;
    }
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    if (link->mode == 1)
        StopWlBeaconTx();
#endif
    WL_TX_RESET = 0xffff;
    WL_TX_BUF_RESET = 0xffff;
    CancelAllWlTx();
    ResetWlBuffers();
}
