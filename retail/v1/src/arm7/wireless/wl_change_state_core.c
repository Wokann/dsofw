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
    #define ACTIVE_LINK (WL_DEVICE->link)

    if (ACTIVE_LINK.state == state)
        return;
    if (ACTIVE_LINK.state == WL_ACTIVE)
        CancelWlTimeout();
    switch (state) {
    case WL_OFF:
        PowerDownWlRadio();
        break;
    case WL_IDLE:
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
