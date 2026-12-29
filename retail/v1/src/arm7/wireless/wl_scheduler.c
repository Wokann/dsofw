#include "wl_driver_calls.h"
#include "wl_device.h"

void ScheduleWlTask(int priority, u16 task)
{
    struct WlScheduler *s = &WL_DEVICE->scheduler;
    struct WlTaskEntry *entries = s->tasks;
    u32 mask = DisableWlIrqs(WL_TASK_IRQ);

    if (!entries[task].queued) {
        entries[task].queued = 1;
        entries[task].next = WL_NO_TASK;
        if (s->tail[priority] == WL_NO_TASK)
            s->head[priority] = task;
        else
            s->tasks[s->tail[priority]].next = task;
        s->tail[priority] = task;
        if (priority < s->priority)
            s->priority = priority;
    }
    EnableWlIrqs(mask);
    /* Wake the blocking receiver with a null message. / 发送空消息唤醒阻塞的接收任务。 */
    if (priority != 3 && s->runningPriority == 3)
        RadioSendMessage(WL_DEVICE->requestQueue, 0, 0);
}
