#include "thread.h"

static struct Mutex *PopThreadMutex(struct Thread *thread);

void InitMutex(struct Mutex *mutex)
{
    mutex->waiters = 0;
    mutex->owner = 0;
    mutex->count = 0;
}

void ReleaseThreadMutexes(struct Thread *thread)
{
    while (thread->firstMutex) {
        struct Mutex *mutex = PopThreadMutex(thread);

        mutex->count = 0;
        mutex->owner = 0;
        WakeThreads(&mutex->waiters);
    }
}

static struct Mutex *PopThreadMutex(struct Thread *thread)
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
