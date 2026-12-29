#include "wl_driver_calls.h"
#include "wl_device.h"

u16 PopWlTask(u16 priority)
{
    struct WlScheduler *s = &WL_DEVICE->scheduler;
    u32 mask = DisableWlIrqs(WL_TASK_IRQ);
    u16 task = s->head[priority];

    if (task != WL_NO_TASK) {
        struct WlTaskEntry *entries = s->tasks;
        entries[task].queued = 0;
        if (entries[task].next == WL_NO_TASK) {
            s->head[priority] = WL_NO_TASK;
            s->tail[priority] = WL_NO_TASK;
        } else {
            s->head[priority] = entries[task].next;
            entries[task].next = WL_NO_TASK;
        }
    }
    EnableWlIrqs(mask);
    return task;
}
