#include "wl_device.h"

void UninstallWlIrq(void);
void ExitWlThreadVeneer(void);
int FreeWlMessageVeneer(struct WlQueue *queue, struct DriverMessage *message);

#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR

/* Both pointers refer to the operation field. / 两个指针均指向消息的操作码字段。 */
static inline struct DriverMessage *EventMessage(void *operation)
{
    return (struct DriverMessage *)((u8 *)operation - sizeof(((struct DriverMessage *)0)->header));
}

void ExitWlTaskThread(void)
{
    struct WlBuffers *buffers = &WL_DEVICE->buffers;

    UninstallWlIrq();
    FreeWlMessageVeneer(&buffers->events, EventMessage(WL_DEVICE->config));
    FreeWlMessageVeneer(&buffers->events, EventMessage(WL_DEVICE->link.gameInfo));
    ExitWlThreadVeneer();
}
#endif
