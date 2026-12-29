#include "wl_driver_calls.h"
#include "wl_device.h"

#if FW_REGION == INTL && FW_INTL_VERSION < 3
    void RunWlTask(WlTask *task);
#endif

void WlTaskThread(void *arg)
{
    struct WlScheduler *s = &WL_DEVICE->scheduler;
    struct DriverMessage *message;
    u32 mask;

    s->priority = 0;
    s->runningTask = 0;
    for (;;) {
        if (RadioReceiveMessage(WL_DEVICE->requestQueue, (void **)&message, 0))
            QueueWlRequest(&message);
        mask = DisableWlIrqs(WL_TASK_IRQ);
        s->runningPriority = s->priority;
        if (s->head[s->runningPriority] == WL_NO_TASK) {
        #if FW_REGION == INTL && FW_INTL_VERSION < 3
            s->priority++;
        #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
            s->priority = s->priority + 1;
        #endif
            EnableWlIrqs(mask);
            continue;
        }
        EnableWlIrqs(mask);
        s->runningTask = PopWlTask(s->runningPriority);
    #if FW_REGION == INTL && FW_INTL_VERSION < 3
        RunWlTask(s->tasks[s->runningTask].handler);
    #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
        s->tasks[s->runningTask].handler();
    #endif
        s->runningTask = WL_NO_TASK;
    }
}
