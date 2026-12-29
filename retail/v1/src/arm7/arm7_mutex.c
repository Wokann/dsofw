#include "arm7_thread.h"

static struct Mutex *PopMutex(struct Thread *thread);
static void UnlinkMutex(struct Thread *thread, struct Mutex *mutex);
static void AppendMutex(struct Thread *thread, struct Mutex *mutex);

void Arm7InitMutex(struct Mutex *mutex)
{
    mutex->waiters = 0;
    mutex->owner = 0;
    mutex->count = 0;
}

void Arm7LockMutex(struct Mutex *mutex)
{
    u32 mask = Arm7DisableIrq();
    struct Thread *current = Arm7Scheduler.current;

    for (;;) {
        if (!mutex->owner) {
            mutex->owner = current;
        #if FW_REGION == INTL && FW_INTL_VERSION < 3
            mutex->count++;
        #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
            mutex->count = (int)(mutex->count + 1);
        #endif
            AppendMutex(current, mutex);
            break;
        }
        if (mutex->owner == current) {
        #if FW_REGION == INTL && FW_INTL_VERSION < 3
            mutex->count++;
        #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
            mutex->count = (int)(mutex->count + 1);
        #endif
            break;
        }
        current->waitingFor = mutex;
        Arm7SleepThread(&mutex->waiters);
        current->waitingFor = 0;
    }
    Arm7RestoreIrq(mask);
}

void Arm7UnlockMutex(struct Mutex *mutex)
{
    u32 mask = Arm7DisableIrq();
    struct Thread *current = Arm7Scheduler.current;

    if (mutex->owner == current) {
    #if FW_REGION == INTL && FW_INTL_VERSION < 3
        mutex->count--;
    #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
        mutex->count = (int)(mutex->count - 1);
    #endif
        if (!mutex->count) {
            UnlinkMutex(current, mutex);
            mutex->owner = 0;
            Arm7WakeThreads(&mutex->waiters);
        }
    }
    Arm7RestoreIrq(mask);
}

void Arm7ReleaseThreadMutexes(struct Thread *thread)
{
    while (thread->firstMutex) {
        struct Mutex *mutex = PopMutex(thread);
        mutex->count = 0;
        mutex->owner = 0;
        Arm7WakeThreads(&mutex->waiters);
    }
}

static void AppendMutex(struct Thread *thread, struct Mutex *mutex)
{
    struct Mutex *last = thread->lastMutex;

    if (!last)
        thread->firstMutex = mutex;
    else {
        /* V1 links through the head, even when the tail differs.
         * V1 在非空链表中通过首节点写入后继。 */
        thread->firstMutex->next = mutex;
    }
    mutex->prev = last;
    mutex->next = 0;
    thread->lastMutex = mutex;
}

static void UnlinkMutex(struct Thread *thread, struct Mutex *mutex)
{
    struct Mutex *next = mutex->next;
    struct Mutex *prev = mutex->prev;

    if (!next)
        thread->lastMutex = prev;
    else
        next->prev = prev;
    if (!prev)
        thread->firstMutex = next;
    else
        prev->next = next;
}

static struct Mutex *PopMutex(struct Thread *thread)
{
    struct Mutex *mutex = thread->firstMutex;
    struct Mutex *next = mutex->next;

    if (!next)
        thread->lastMutex = 0;
    else
        next->prev = 0;
    thread->firstMutex = next;
    return mutex;
}
