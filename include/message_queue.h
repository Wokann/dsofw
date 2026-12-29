#ifndef MESSAGE_QUEUE_H
#define MESSAGE_QUEUE_H

#include "thread.h"

enum { MESSAGE_BLOCK = 1 };

struct MessageQueue {
    ThreadQueue senders, receivers;
    void **messages;
    int capacity;
    int first;
    int count;
};

void InitMessageQueue(struct MessageQueue *queue, void **buffer, int capacity);
int SendMessage(struct MessageQueue *queue, void *message, int flags);
int ReceiveMessage(struct MessageQueue *queue, void **message, int flags);

#endif
