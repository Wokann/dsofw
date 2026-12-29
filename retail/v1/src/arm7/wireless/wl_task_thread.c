#include "wl_driver_calls.h"
#include "wl_device.h"

void RunWlTask(WlTask *task);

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
            s->priority++;
            EnableWlIrqs(mask);
            continue;
        }
        EnableWlIrqs(mask);
        s->runningTask = PopWlTask(s->runningPriority);
        RunWlTask(s->tasks[s->runningTask].handler);
        s->runningTask = WL_NO_TASK;
    }
}
