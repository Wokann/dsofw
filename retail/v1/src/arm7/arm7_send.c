#include "common/queue.h"

void Arm7InitMessageQueue(struct MessageQueue *queue, void **buffer, int capacity)
{
    QueueInit(queue, buffer, capacity);
}

int Arm7SendMessage(struct MessageQueue *queue, void *message, int flags)
{
    return QueueSend(queue, message, flags);
}
