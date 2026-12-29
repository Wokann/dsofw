#include "wl_device.h"

void StopWlActivityVeneer(void);
void FinishWlManagement(void);
void PowerDownWlRadio(void);
u16 PopWlTaskVeneer(u16 priority);
void ScheduleWlTaskVeneer(int priority, u16 task);

#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
void ShutDownWlRadio(void)
{
    WL_DEVICE->settings.initErrors |= 0x8000;
    if (WL_DEVICE->link.state) {
        StopWlActivityVeneer();
        if (WL_DEVICE->management.mlme.state) {
            WL_DEVICE->management.mlme.state = 0;
            WL_DEVICE->management.mlme.reply->result = 6;
            FinishWlManagement();
        }
        PowerDownWlRadio();
    }
    /* Drain priority 3 before scheduling thread exit. / 清空优先级 3 的队列后再安排退出。 */
    while (PopWlTaskVeneer(3) != 0xffff) {
    }
    ScheduleWlTaskVeneer(3, 23);
}

/* Both pointers refer to the operation field. / 两个指针均指向消息的操作码字段。 */

#endif
