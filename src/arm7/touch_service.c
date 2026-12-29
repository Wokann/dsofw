#include "touch_service.h"

struct TouchService TouchService;

void Arm7HaltUntilReset(void);

void SampleTouchPanel(union TouchPacket *packet, int tolerance, int retries)
{
    u16 sample;
    int contact, i;

    if (tolerance < 0)
        tolerance = -tolerance;
    contact = CheckPenContact();
    if (!contact) {
        packet->bits.x = 0;
        packet->bits.y = 0;
        packet->bits.pressed = 0;
        packet->bits.invalid = INVALID_BOTH;
        TouchDown = 0;
        return;
    }
    packet->bits.invalid = SampleTouchAxis(&sample, tolerance, retries, 0);
    packet->bits.x = sample;
    if (SampleTouchAxis(&sample, tolerance, retries, 1) == INVALID_Y) {
        if (packet->bits.invalid == INVALID_X)
            packet->bits.invalid = INVALID_BOTH;
        else
            packet->bits.invalid = INVALID_Y;
    }
    packet->bits.y = sample;
    SPI_CONTROL = TOUCH_HOLD;
    for (i = 0; i < 12; i++) {
        SPI_DATA = 0;
        WaitSpi();
    }
    SPI_CONTROL = TOUCH_SELECT;
    SPI_DATA = 0;
    WaitSpi();
    if (contact == PEN_UNSTABLE)
        packet->bits.invalid = INVALID_BOTH;

    switch (CheckPenContact()) {
    case PEN_UNSTABLE:
        packet->bits.pressed = 1;
        packet->bits.invalid = INVALID_BOTH;
        TouchDown = 0;
        break;
    case PEN_PRESSED:
        packet->bits.pressed = 1;
        TouchDown = 1;
        break;
    case PEN_RELEASED:
        packet->bits.pressed = 0;
        TouchDown = 0;
        break;
    default:
        Arm7HaltUntilReset();
    }
}

void InitTouchService(void)
{
    int i;

    TouchService.mode = TOUCH_IDLE;
    TouchService.tolerance = 30;
    TouchService.retries = 5;
    for (i = 0; i < 16; i++)
        TouchService.words[i] = 0;
    if (!Arm7ScanlineAlarmsReady())
        Arm7InitScanlineAlarms();
    for (i = 0; i < 4; i++) {
        struct ScanlineAlarm *alarm = &TouchService.alarms[i];
        Arm7CreateScanlineAlarm(alarm);
        Arm7SetScanlineTag(alarm, TOUCH_ALARM_TAG);
    }
    WaitSpi();
    ResetTouchAdc();
}

void ReceiveTouchWord(u32 word)
{
    u16 command, count, line;
    int i;

    if (word & START_WORD) {
        for (i = 0; i < 16; i++)
            TouchService.words[i] = 0;
    }
    TouchService.words[(word & 0xf0000) >> 16] = word;
    if (!(word & END_WORD))
        return;

    command = (TouchService.words[0] & 0xff00) >> 8;
    switch (command) {
    case TOUCH_FILTER:
        SetTouchFilter(TouchService.words[0] & 0xff, TouchService.words[1]);
        break;
    case TOUCH_SAMPLE:
        if (!QueueSpiTask(TOUCH_DEVICE, command, 0))
            ReplySpi(command, BUSY);
        break;
    case TOUCH_START:
        if (TouchService.mode != TOUCH_IDLE) {
            ReplySpi(command, BAD_STATE);
            return;
        }
        count = TouchService.words[0] & 0xff;
        if (!count || count > 4) {
            ReplySpi(command, BAD_ARGUMENT);
            return;
        }
        line = TouchService.words[1];
        if (line >= FRAME_LINES) {
            ReplySpi(command, BAD_ARGUMENT);
            return;
        }
        if (!QueueSpiTask(TOUCH_DEVICE, command, 2, count, line)) {
            ReplySpi(command, BUSY);
            return;
        }
        TouchService.mode = TOUCH_STARTING;
        break;
    case TOUCH_STOP:
        if (TouchService.mode != TOUCH_RUNNING) {
            ReplySpi(command, BAD_STATE);
            return;
        }
        if (!QueueSpiTask(TOUCH_DEVICE, command, 0)) {
            ReplySpi(command, BUSY);
            return;
        }
        TouchService.mode = TOUCH_STOPPING;
        break;
    default:
        ReplySpi(command, UNKNOWN_COMMAND);
        break;
    }
}
