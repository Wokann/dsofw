#include "touch_service.h"
#include "arm7_keys.h"

u16 TouchDown;

#define PEN_UP (KEY_XY & 0x40)

int CheckPenContact(void)
{
    Arm7SetRcntMode(RCNT_GPIO);
    WaitSpi();
    ResetTouchAdc();
    if (!TouchDown) {
        if (!PEN_UP)
            return PEN_PRESSED;
        return PEN_RELEASED;
    }
    if (!PEN_UP)
        return PEN_PRESSED;
    ResetTouchAdc();
    if (PEN_UP)
        return PEN_RELEASED;
    return PEN_UNSTABLE;
}
