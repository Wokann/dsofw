#include "arm7_thread.h"
#include "system_work.h"

struct Thread **Arm7CurrentThread;
int Arm7ThreadsInitialized;
struct Scheduler Arm7Scheduler;
struct Thread Arm7MainThread;
extern u8 SharedWramStart[], Arm7SystemStackSize[], Arm7IrqStackSize[];

#define ARM7_IRQ_STACK_TOP ((u8 *)0x0380ff80)
#define IRQ_STACK_BOTTOM (ARM7_IRQ_STACK_TOP - (u32)Arm7IrqStackSize)

int Arm7FindFreeThreadId(void)
{
    int id;

    for (id = 0; id < 16; id++) {
        if (!Arm7Scheduler.byId[id])
            return id;
    }
    return -1;
}

void Arm7InsertThread(struct Thread *thread)
{
    struct Thread *p = Arm7Scheduler.head;
    struct Thread *prev = 0;

    for (; p && p->priority < thread->priority; p = p->next)
        prev = p;
    if (!prev) {
        thread->next = Arm7Scheduler.head;
        Arm7Scheduler.head = thread;
    } else {
        thread->next = prev->next;
        prev->next = thread;
    }
}

void Arm7UnlinkThread(struct Thread *thread)
{
    struct Thread *p = Arm7Scheduler.head;
    struct Thread *prev = 0;

    for (; p && p != thread; p = p->next)
        prev = p;
    if (!prev)
        Arm7Scheduler.head = thread->next;
    else
        prev->next = thread->next;
}

void Arm7InitThreads(void)
{
    int i;
    u8 *bottom;
    u32 stackSize;

    if (Arm7ThreadsInitialized)
        return;
    Arm7ThreadsInitialized = 1;
    for (i = 0; i < 16; i++)
        Arm7Scheduler.byId[i] = 0;

    Arm7CurrentThread = &Arm7Scheduler.current;
    Arm7MainThread.priority = 16;
    Arm7MainThread.id = 0;
    Arm7MainThread.state = READY;
    Arm7MainThread.next = 0;
    Arm7MainThread.waitObject = 0;
    Arm7Scheduler.byId[0] = &Arm7MainThread;
    Arm7Scheduler.head = &Arm7MainThread;
    Arm7Scheduler.current = &Arm7MainThread;

    stackSize = (u32)Arm7SystemStackSize;
    bottom = !stackSize ? SharedWramStart - stackSize : IRQ_STACK_BOTTOM - stackSize;

    Arm7MainThread.stackHigh = IRQ_STACK_BOTTOM;
    Arm7MainThread.stackLow = bottom;
    Arm7MainThread.stackWarning = 0;
    *(u32 *)(Arm7MainThread.stackHigh - 4) = STACK_TOP_GUARD;
    *(u32 *)Arm7MainThread.stackLow = STACK_BOTTOM_GUARD;
    Arm7MainThread.joinQueue = 0;
    Arm7Scheduler.priority = 16;
    Arm7Scheduler.pending = 0;
    Arm7Scheduler.disabled = 0;
    SYSTEM_WORK->arm7Threads = &Arm7Scheduler;
    Arm7SetThreadSwitchCallback(0);
}
