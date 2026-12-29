#include "arm7_thread.h"

void PrepareThreadContext(struct ThreadContext *ctx, ThreadEntry entry, void *sp);
void FillThreadStack(u32 value, void *dst, u32 size);

void Arm7CreateThread(struct Thread *thread, ThreadEntry entry, void *arg, u8 *top,
                      u32 size, u32 priority)
{
    u32 mask = Arm7DisableIrq();
    int id = Arm7FindFreeThreadId();
    u8 *bottom;

    if (id < 0) {
        Arm7RestoreIrq(mask);
        return;
    }
    thread->priority = priority;
    thread->id = id;
    thread->state = WAITING;
    Arm7Scheduler.byId[id] = thread;
    Arm7InsertThread(thread);
    thread->stackHigh = top;
    bottom = top - size;
    thread->stackLow = bottom;
    thread->stackWarning = 0;
    *(u32 *)(thread->stackHigh - 4) = STACK_TOP_GUARD;
    *(u32 *)thread->stackLow = STACK_BOTTOM_GUARD;
    PrepareThreadContext(&thread->context, entry, top - 4);
    thread->context.registers[0] = (u32)arg;
    thread->context.lr = Arm7ExitThread;
    {
        volatile u32 zero = 0;
        FillThreadStack(zero, bottom + 4, size - 8);
    }
    thread->waitingFor = 0;
    thread->firstMutex = 0;
    thread->lastMutex = 0;
    Arm7RestoreIrq(mask);
}

void Arm7ExitThread(void)
{
    struct Thread *thread;

    Arm7DisableIrq();
    thread = *Arm7CurrentThread;
    Arm7ReleaseThreadMutexes(thread);
    Arm7UnlinkThread(thread);
    Arm7Scheduler.byId[thread->id] = 0;
    thread->state = TERMINATED;
    Arm7WakeThreads(&thread->joinQueue);
    Arm7Reschedule();
}

void Arm7SleepThread(ThreadQueue *queue)
{
    u32 mask = Arm7DisableIrq();
    struct Thread *thread = *Arm7CurrentThread;

    if (queue)
        *queue |= (u16)(1UL << thread->id);
    thread->state = WAITING;
    Arm7Reschedule();
    Arm7RestoreIrq(mask);
}

void Arm7WakeThreads(ThreadQueue *queue)
{
    u32 mask = Arm7DisableIrq();
    /* One bit per thread ID. / 每一位对应一个线程 ID。 */
    u32 waiting = *queue;

    if (waiting) {
        struct Thread *thread;

        for (thread = Arm7Scheduler.head; thread; thread = thread->next) {
            if (waiting & (1UL << thread->id))
                thread->state = READY;
        }
        *queue = 0;
        Arm7Reschedule();
    }
    Arm7RestoreIrq(mask);
}

void Arm7WakeThread(struct Thread *thread)
{
    u32 mask = Arm7DisableIrq();
    thread->state = READY;
    Arm7Reschedule();
    Arm7RestoreIrq(mask);
}

struct Thread *Arm7FindReadyThread(void)
{
    struct Thread *thread = Arm7Scheduler.head;

    while (thread && thread->state != READY)
        thread = thread->next;
    return thread;
}
