#include "nitro/mi.h"
#include "thread.h"
#include "system_work.h"

#define IRQ_STACK_BOTTOM (DtcmRuntimeStart + (u32)IrqStackTopOffset - (u32)IrqStackSize)
#define STACK_TOP_GUARD 0xfddb597d
#define STACK_BOTTOM_GUARD 0x7bf9dd5b

struct Thread **CurrentThread;
SwitchCallback SystemSwitchCallback;
int ThreadsInitialized;
struct Scheduler Scheduler;
struct Thread MainThread;
struct Thread IdleThread;
u32 IdleStack[50];

extern u8 DtcmRuntimeStart[], DtcmRuntimeEnd[];
extern u8 SystemStackSize[], IrqStackSize[], IrqStackTopOffset[];

void IdleThreadMain(void *arg);
SwitchCallback SetThreadSwitchCallback(SwitchCallback callback);
void Arm9CreateThread(struct Thread *, ThreadEntry, void *, u8 *, u32, u32);

u32 Arm9GetProcessorMode(void);
void Arm9WaitForInterrupt(void);
void Arm9InitThreadContext(struct ThreadContext *ctx, ThreadEntry entry, void *sp);
int Arm9SaveThreadContext(struct ThreadContext *ctx);
void Arm9LoadThreadContext(struct ThreadContext *ctx);
struct Thread *FindReadyThread(void);
int FindFreeThreadId(void);
void UnlinkThread(struct Thread *thread);
void InsertThread(struct Thread *thread);
void Reschedule(void);
void Arm9ExitThread(void);

int FindFreeThreadId(void)
{
    int id;

    for (id = 0; id < 16; id++) {
        if (!Scheduler.byId[id])
            return id;
    }
    return -1;
}

void InsertThread(struct Thread *thread)
{
    struct Thread *p = Scheduler.head;
    struct Thread *prev = 0;

    for (; p && p->priority < thread->priority; p = p->next)
        prev = p;
    if (!prev) {
        thread->next = Scheduler.head;
        Scheduler.head = thread;
    } else {
        thread->next = prev->next;
        prev->next = thread;
    }
}

void UnlinkThread(struct Thread *thread)
{
    struct Thread *p = Scheduler.head;
    struct Thread *prev = 0;

    for (; p && p != thread; p = p->next)
        prev = p;
    if (!prev)
        Scheduler.head = thread->next;
    else
        prev->next = thread->next;
}

void InitThreads(void)
{
    int i;
    u8 *bottom;
    u32 stackSize;

    if (ThreadsInitialized)
        return;
    ThreadsInitialized = 1;
    for (i = 0; i < 16; i++)
        Scheduler.byId[i] = 0;

    CurrentThread = &Scheduler.current;
    MainThread.priority = 16;
    MainThread.id = 0;
    MainThread.state = READY;
    MainThread.next = 0;
    MainThread.waitObject = 0;
    Scheduler.byId[0] = &MainThread;
    Scheduler.head = &MainThread;
    Scheduler.current = &MainThread;

    stackSize = (u32)SystemStackSize;
    /* A zero size uses the free DTCM above the data section. / 大小为零时使用数据段后的可用 DTCM。 */
    bottom = !stackSize ? DtcmRuntimeEnd - stackSize : IRQ_STACK_BOTTOM - stackSize;

    MainThread.stackHigh = IRQ_STACK_BOTTOM;
    MainThread.stackLow = bottom;
    MainThread.stackWarning = 0;
    *(u32 *)(MainThread.stackHigh - 4) = STACK_TOP_GUARD;
    *(u32 *)MainThread.stackLow = STACK_BOTTOM_GUARD;
    MainThread.joinQueue = 0;
    Scheduler.priority = 16;
    Scheduler.pending = 0;
    Scheduler.disabled = 0;
    SYSTEM_WORK->arm9Threads = &Scheduler;
    SetThreadSwitchCallback(0);
    Arm9CreateThread(&IdleThread, IdleThreadMain, 0, (u8 *)(IdleStack + 50), sizeof(IdleStack), 31);
    IdleThread.priority = 32;
    IdleThread.state = READY;
}

void Arm9CreateThread(struct Thread *thread, ThreadEntry entry, void *arg, u8 *top,
                      u32 size, u32 priority)
{
    u32 mask = Arm9DisableIrqReturnPriorMask();
    int id = FindFreeThreadId();
    u8 *bottom;

    if (id < 0) {
        Arm9RestoreIrqMask(mask);
        return;
    }
    thread->priority = priority;
    thread->id = id;
    thread->state = WAITING;
    Scheduler.byId[id] = thread;
    InsertThread(thread);
    thread->stackHigh = top;
    bottom = top - size;
    thread->stackLow = bottom;
    thread->stackWarning = 0;
    *(u32 *)(thread->stackHigh - 4) = STACK_TOP_GUARD;
    *(u32 *)thread->stackLow = STACK_BOTTOM_GUARD;
    Arm9InitThreadContext(&thread->context, entry, top - 4);
    thread->context.registers[0] = (u32)arg;
    thread->context.lr = Arm9ExitThread;
    {
        volatile u32 zero = 0;
        MIi_CpuClear32(zero, bottom + 4, size - 8);
    }
    thread->waitingFor = 0;
    thread->firstMutex = 0;
    thread->lastMutex = 0;
    Arm9RestoreIrqMask(mask);
}

void Arm9ExitThread(void)
{
    struct Thread *thread;

    Arm9DisableIrqReturnPriorMask();
    thread = *CurrentThread;
    ReleaseThreadMutexes(thread);
    UnlinkThread(thread);
    Scheduler.byId[thread->id] = 0;
    thread->state = TERMINATED;
    WakeThreads(&thread->joinQueue);
    Reschedule();
}

void SleepThread(ThreadQueue *queue)
{
    u32 mask = Arm9DisableIrqReturnPriorMask();
    struct Thread *thread = *CurrentThread;

    if (queue)
        *queue |= (u16)(1UL << thread->id);
    thread->state = WAITING;
    Reschedule();
    Arm9RestoreIrqMask(mask);
}

void WakeThreads(ThreadQueue *queue)
{
    u32 mask = Arm9DisableIrqReturnPriorMask();
    /* One bit per thread ID. / 每一位对应一个线程 ID。 */
    u32 waiting = *queue;

    if (waiting) {
        struct Thread *thread;

        for (thread = Scheduler.head; thread; thread = thread->next) {
            if (waiting & (1UL << thread->id))
                thread->state = READY;
        }
        *queue = 0;
        Reschedule();
    }
    Arm9RestoreIrqMask(mask);
}

struct Thread *FindReadyThread(void)
{
    struct Thread *thread = Scheduler.head;

    while (thread && thread->state != READY)
        thread = thread->next;
    return thread;
}

void Reschedule(void)
{
    struct Scheduler *info = &Scheduler;
    struct Thread *current, *next;

    /* Defer a switch until IRQ return. / 中断中只标记请求，返回时再切换。 */
    if (info->disabled || Arm9GetProcessorMode() == 0x12) {
        info->pending = 1;
        return;
    }
    current = *CurrentThread;
    next = FindReadyThread();
    if (current != next && next) {
        if (Arm9SaveThreadContext(&current->context))
            return;
        if (SystemSwitchCallback)
            SystemSwitchCallback(current, next);
        if (info->onSwitch)
            info->onSwitch(current, next);
        Scheduler.current = next;
        Arm9LoadThreadContext(&next->context);
    }
}

SwitchCallback SetThreadSwitchCallback(SwitchCallback callback)
{
    u32 mask = Arm9DisableIrqReturnPriorMask();
    SwitchCallback previous = Scheduler.onSwitch;

    Scheduler.onSwitch = callback;
    Arm9RestoreIrqMask(mask);
    return previous;
}

void IdleThreadMain(void *arg)
{
    Arm9EnableIrqReturnPriorMask();
    for (;;)
        Arm9WaitForInterrupt();
}
