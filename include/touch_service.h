#ifndef TOUCH_SERVICE_H
#define TOUCH_SERVICE_H

#include "spi_service.h"
#include "scanline_alarm.h"

struct TouchService {
    u16 words[16];
    int mode, retries, tolerance;
    struct ScanlineAlarm alarms[4];
    short lines[4];
};

extern struct TouchService TouchService;
extern u16 TouchDown;

enum { TOUCH_SAMPLE, TOUCH_START, TOUCH_STOP, TOUCH_FILTER, TOUCH_AUTO = 16 };
enum { TOUCH_IDLE, TOUCH_STARTING, TOUCH_RUNNING, TOUCH_STOPPING };
enum { TOUCH_ALARM_TAG = 0x54505641, FRAME_LINES = 263 };
enum { TOUCH_SELECT = SPI_ENABLE | 0x201, TOUCH_HOLD = TOUCH_SELECT | SPI_HOLD };

static inline void ResetTouchAdc(void)
{
    SPI_CONTROL = TOUCH_HOLD;
    SPI_DATA = 0x84;
    WaitSpi();
    SPI_DATA = 0;
    WaitSpi();
    SPI_CONTROL = TOUCH_SELECT;
    SPI_DATA = 0;
    WaitSpi();
}

void SetTouchFilter(u16 retries, u16 tolerance);
void QueueTouchSample(void *arg);
union TouchPacket {
    u16 half[2];
    struct {
        u32 x : 12;
        u32 y : 12;
        u32 pressed : 1;
        u32 invalid : 2;
    } bits;
};

enum { PEN_RELEASED, PEN_PRESSED, PEN_UNSTABLE };
enum { INVALID_X = 1, INVALID_Y = 2, INVALID_BOTH = 3 };

void SampleTouchPanel(union TouchPacket *packet, int tolerance, int retries);
int CheckPenContact(void);
int SampleTouchAxis(u16 *result, int tolerance, int retries, int axis);

#endif
