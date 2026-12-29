#ifndef ARM7_QUEUE_H
#define ARM7_QUEUE_H

#include "arm7_thread.h"
#include "message_queue.h"

void Arm7InitMessageQueue(struct MessageQueue *queue, void **buffer, int capacity);
int Arm7SendMessage(struct MessageQueue *queue, void *message, int flags);
int Arm7ReceiveMessage(struct MessageQueue *queue, void **message, int flags);

#endif
