#include "types.h"
#include "download_events.h"

u32 Arm9DisableIrqReturnPriorMask(void);
u32 Arm9RestoreIrqMask(u32 mask);

enum { CAPACITY = 4 };

volatile struct DownloadQueue {
    int count, head, tail;
    int events[CAPACITY];
} DownloadQueue;

void ClearDownloadEvents(void)
{
    int i;
    DownloadQueue.count = DownloadQueue.head = DownloadQueue.tail = 0;
    for (i = 0; i < CAPACITY; i++)
        DownloadQueue.events[i] = -1;
}

int PushDownloadEvent(int event)
{
    int success = 0;
    u32 mask = Arm9DisableIrqReturnPriorMask();

    if (DownloadQueue.count < CAPACITY) {
        int index = DownloadQueue.tail;
        DownloadQueue.tail++;
        DownloadQueue.events[index] = event;
        if (DownloadQueue.tail >= CAPACITY)
            DownloadQueue.tail = 0;
        DownloadQueue.count++;
        success = 1;
    }
    Arm9RestoreIrqMask(mask);
    return success;
}

int PopDownloadEvent(void)
{
    int event = -1;
    u32 mask = Arm9DisableIrqReturnPriorMask();

    if (DownloadQueue.count) {
        int index = DownloadQueue.head;
        DownloadQueue.head++;
        event = DownloadQueue.events[index];
        if (DownloadQueue.head >= CAPACITY)
            DownloadQueue.head = 0;
        DownloadQueue.count--;
    }
    Arm9RestoreIrqMask(mask);
    return event;
}

int PeekDownloadEvent(void)
{
    int event = -1;
    if (DownloadQueue.count)
        event = DownloadQueue.events[DownloadQueue.head];
    return event;
}
