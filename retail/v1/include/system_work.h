#ifndef SYSTEM_WORK_H
#define SYSTEM_WORK_H

struct SystemWork {
    unsigned char bootAndSettings[0x1a0];
    unsigned char *arenaLow[9];
    unsigned char *arenaHigh[9];
    unsigned char rtc[8];
    unsigned char reserved[0x388 - 0x1f0];
    unsigned long pxiAvailable[2];
    unsigned char reserved390[6];
    unsigned short wirelessCallbackControl;
    unsigned char reserved398[8];
    struct Scheduler *arm9Threads;
    struct Scheduler *arm7Threads;
};

#define SYSTEM_WORK ((volatile struct SystemWork *)0x027ffc00)

static inline volatile struct SystemWork *GetSystemWork(void)
{
    return SYSTEM_WORK;
}

#endif
