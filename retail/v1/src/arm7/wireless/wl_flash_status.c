#include "wl_flash.h"

void WlReadFlashStatus(u8 *status);

void WaitWlFlash(void)
{
    WaitFlashWriteDisable(WlReadFlashStatus);
}
