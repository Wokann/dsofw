#ifndef THREAD_H
#define THREAD_H

#include "types.h"
#include "arithmetic_context.h"

typedef u16 ThreadQueue;

struct Thread;
struct Mutex;
typedef void (*ThreadEntry)(void *);
typedef void (*SwitchCallback)(struct Thread *, struct Thread *);

struct ThreadContext {
    u32 cpsr;
    u32 registers[13];
    void *sp;
    void (*lr)(void);
    u32 pcPlus4;
    void *svcSp;
#ifndef ARM7
    struct ArithmeticContext arithmetic;
#endif
};

struct Thread {
    struct ThreadContext context;
    int state;
    struct Thread *next;
    int id;
    u32 priority;
    void *waitObject;
    struct Mutex *waitingFor, *firstMutex, *lastMutex;
    u8 *stackLow, *stackHigh;
    u32 stackWarning;
    ThreadQueue joinQueue;
};

struct Mutex {
    ThreadQueue waiters;
    struct Thread *owner;
    int count;
    struct Mutex *prev, *next;
};

void InitMutex(struct Mutex *mutex);

enum { WAITING, READY, TERMINATED };

struct Scheduler {
    u16 pending, priority, disabled;
    struct Thread *current;
    struct Thread *head;
    SwitchCallback onSwitch;
    struct Thread *byId[16];
};

u32 Arm9EnableIrqReturnPriorMask(void);
u32 Arm9DisableIrqReturnPriorMask(void);
u32 Arm9RestoreIrqMask(u32 mask);
void SleepThread(ThreadQueue *queue);
void WakeThreads(ThreadQueue *queue);
void ReleaseThreadMutexes(struct Thread *thread);

#endif
