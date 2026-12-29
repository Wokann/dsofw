#include "wl_task_call.h"
#include "wl_device.h"

void InitWlScheduler(void)
{
    struct WlScheduler *s = &WL_DEVICE->scheduler;
    unsigned i;

    s->priority = 0;
    s->runningPriority = 0;
    for (i = 0; i < 4; i++) {
        s->tail[i] = WL_NO_TASK;
        s->head[i] = s->tail[i];
    }
    for (i = 0; i < WL_TASK_COUNT; i++) {
        s->tasks[i].next = WL_NO_TASK;
        s->tasks[i].queued = 0;
        s->tasks[i].handler = WlTasks[i];
    }
    ScheduleWlTask(3, WL_RECEIVE);
}
