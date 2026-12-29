#include "common/queue.h"

int Arm7ReceiveMessage(struct MessageQueue *queue, void **message, int flags)
{
    return QueueReceive(queue, message, flags);
}
