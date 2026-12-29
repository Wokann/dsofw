#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    #define EnableWlTxPower EnableWlTxPowerFromState
    #define PowerDownWlRadio PowerDownWlRadioFromState
    #define PowerUpWlRadio PowerUpWlRadioFromState
    #define SetWlPowerForce SetWlPowerForceFromState
    #define StartWlMaintenance StartWlMaintenanceFromState
#endif

#include "wl_driver_calls.h"
#include "wl_alarm.h"
#include "wl_registers.h"

int SetWlPowerForce(u16 value);
void PowerDownWlRadio(void);
void PowerUpWlRadio(void);
void StopWlActivity(void);
void EnableWlTxPower(void);

void ClearWlAssociationId(void);

void ChangeWlState(u16 state)
{
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    #define ACTIVE_LINK (WL_DEVICE->link)
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    struct WlLink *link = &WL_DEVICE->link;
#define ACTIVE_LINK (*link)
#endif

    if (ACTIVE_LINK.state == state)
        return;
    if (ACTIVE_LINK.state == WL_ACTIVE)
        CancelWlTimeout();
    switch (state) {
    case WL_OFF:
        PowerDownWlRadio();
        break;
    case WL_IDLE:
    #if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
        SetWlPowerForce(0);
    #endif
        StopWlActivity();
        PowerUpWlRadio();
        break;
    case WL_ACTIVE:
        if (ACTIVE_LINK.mode == 2)
            EnableWlTxPower();
        StartWlMaintenance(100, OnWlMaintenance);
        break;
    }
    ACTIVE_LINK.state = state;
#undef ACTIVE_LINK
}
