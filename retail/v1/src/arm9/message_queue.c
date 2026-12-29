#include "common/queue.h"

void InitMessageQueue(struct MessageQueue *queue, void **buffer, int capacity)
{
    QueueInit(queue, buffer, capacity);
}

int SendMessage(struct MessageQueue *queue, void *message, int flags)
{
    return QueueSend(queue, message, flags);
}

int ReceiveMessage(struct MessageQueue *queue, void **message, int flags)
{
    return QueueReceive(queue, message, flags);
}
