#include "wl_flash.h"

void WlReadFlashStatus(u8 *status);

#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    void WlSendFlashFF(void);
#endif

void WaitWlFlash(void)
{
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    WaitFlashWriteDisable(WlReadFlashStatus);
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    volatile u32 status;

    /* Retry with FF on bit 5, otherwise wait for the write to finish.
     * 位 5 置位时发送 FF 后重读，否则等待写入结束。 */
    for (;;) {
        WlReadFlashStatus((u8 *)&status);
        if (status & 0x20)
            WlSendFlashFF();
        else if (!(status & 1))
            break;
    }
#endif
}

