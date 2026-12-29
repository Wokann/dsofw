#include "wl_device.h"

void InitWlQueue(struct WlQueue *queue, u16 id)
{
    queue->first = NO_MESSAGE;
    queue->last = NO_MESSAGE;
    queue->count = 0;
    queue->id = id;
}
