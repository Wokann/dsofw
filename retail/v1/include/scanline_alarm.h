#ifndef SCANLINE_ALARM_H
#define SCANLINE_ALARM_H

#include "arm7_thread.h"

typedef void (*ScanlineHandler)(void *);

struct ScanlineAlarm {
    ScanlineHandler handler;
    void *arg;
    u32 tag;

    short line, delay;
    struct ScanlineAlarm *prev, *next;
    int periodic, fired;
};

int Arm7ScanlineAlarmsReady(void);
void Arm7InitScanlineAlarms(void);
void Arm7CreateScanlineAlarm(struct ScanlineAlarm *alarm);
void Arm7SetScanlineTag(struct ScanlineAlarm *alarm, u32 tag);
void Arm7CancelScanlineTag(u32 tag);
void Arm7SetScanlineAlarm(struct ScanlineAlarm *alarm, int line,
                          ScanlineHandler handler, void *arg);
void Arm7SetPeriodicScanlineAlarm(struct ScanlineAlarm *alarm, int line, int delay,
                                 ScanlineHandler handler, void *arg);

#endif
