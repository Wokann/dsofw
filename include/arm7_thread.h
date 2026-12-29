#ifndef ARM7_THREAD_H
#define ARM7_THREAD_H

#include "thread.h"

extern struct Scheduler Arm7Scheduler;
extern struct Thread **Arm7CurrentThread;

u32 Arm7DisableIrq(void);
u32 Arm7RestoreIrq(u32 mask);
void Arm7SleepThread(ThreadQueue *queue);
void Arm7WakeThreads(ThreadQueue *queue);
void Arm7ReleaseThreadMutexes(struct Thread *thread);
void Arm7InitMutex(struct Mutex *mutex);
void Arm7LockMutex(struct Mutex *mutex);
void Arm7UnlockMutex(struct Mutex *mutex);

#define STACK_TOP_GUARD 0xd73bfdf7
#define STACK_BOTTOM_GUARD 0xfbdd37bb

extern SwitchCallback Arm7SystemSwitchCallback;

void Arm7InitThreads(void);
void Arm7ExitThread(void);
void Arm7Reschedule(void);
struct Thread *Arm7FindReadyThread(void);
void Arm7WakeThread(struct Thread *thread);
void Arm7InsertThread(struct Thread *thread);
void Arm7UnlinkThread(struct Thread *thread);
int Arm7FindFreeThreadId(void);
SwitchCallback Arm7SetThreadSwitchCallback(SwitchCallback callback);
void Arm7CreateThread(struct Thread *thread, ThreadEntry entry, void *arg, u8 *top,
                      u32 size, u32 priority);

#endif
