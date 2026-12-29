#ifndef COMMON_QUEUE_H
#define COMMON_QUEUE_H

/* Both CPUs use the same ring buffer with their own interrupt and thread services.
 * 两颗 CPU 使用相同的环形队列，各自调用本机的中断和线程服务。 */
#ifdef ARM7
#include "arm7_queue.h"

static inline u32 LockQueue(void) { return Arm7DisableIrq(); }
static inline void UnlockQueue(u32 mask) { Arm7RestoreIrq(mask); }
static inline void WaitOnQueue(ThreadQueue *q) { Arm7SleepThread(q); }
static inline void NotifyQueue(ThreadQueue *q) { Arm7WakeThreads(q); }
#else
#include "message_queue.h"

static inline u32 LockQueue(void) { return Arm9DisableIrqReturnPriorMask(); }
static inline void UnlockQueue(u32 mask) { Arm9RestoreIrqMask(mask); }
static inline void WaitOnQueue(ThreadQueue *q) { SleepThread(q); }
static inline void NotifyQueue(ThreadQueue *q) { WakeThreads(q); }
#endif

static inline int WrapIndex(int index, int capacity) { return index % capacity; }

static inline void QueueInit(struct MessageQueue *queue, void **buffer, int capacity)
{
    queue->senders = 0;
    queue->receivers = 0;
    queue->messages = buffer;
    queue->capacity = capacity;
    queue->first = 0;
    queue->count = 0;
}

static inline int QueueSend(struct MessageQueue *queue, void *message, int flags)
{
    u32 mask = LockQueue();

    while (queue->capacity <= queue->count) {
        if (!(flags & MESSAGE_BLOCK)) {
            UnlockQueue(mask);
            return 0;
        }
        WaitOnQueue(&queue->senders);
    }

    queue->messages[WrapIndex(queue->first + queue->count, queue->capacity)] = message;
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    queue->count++;
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    queue->count = (int)(queue->count + 1);
#endif
    NotifyQueue(&queue->receivers);
    UnlockQueue(mask);
    return 1;
}

static inline int QueueReceive(struct MessageQueue *queue, void **message, int flags)
{
    u32 mask = LockQueue();

    while (!queue->count) {
        if (!(flags & MESSAGE_BLOCK)) {
            UnlockQueue(mask);
            return 0;
        }
        WaitOnQueue(&queue->receivers);
    }

    if (message)
        *message = queue->messages[queue->first];
    queue->first = WrapIndex(queue->first + 1, queue->capacity);
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    queue->count--;
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    queue->count = (int)(queue->count - 1);
#endif
    NotifyQueue(&queue->senders);
    UnlockQueue(mask);
    return 1;
}

#endif
