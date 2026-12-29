#include "wl_alarm.h"
#include "wl_registers.h"

#define WL_RF_PINS WL_REGISTER(0x19c)
#define WL_RF_STATUS WL_REGISTER(0x214)

#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
void WaitForWlRfIdle(void)
{
    /* Wait until the radio stops using the current ID. / 等待射频状态允许清除关联 ID。 */
    while ((WL_RF_PINS & 1) || WL_RF_STATUS == 6 || WL_RF_STATUS == 5
    #ifdef USG
           || WL_RF_STATUS == 7 || WL_RF_STATUS == 8
    #endif
    ) {}
}
#endif

void ClearWlAssociationId(void);
