#include "arm7_queue.h"
#include "arm7_alarm.h"
#include "rtc_device.h"
#include "pxi_fifo.h"
#include "system_work.h"

struct RtcService {
    struct MessageQueue queue;
    void *messages[4];
    struct Thread worker;
    u8 workerStack[0x100];
    int busy;
    u16 command;
    struct Thread monitor;
    ThreadQueue waiters;
    u8 monitorStack[0x100] __attribute__((aligned(4)));
    struct TimerAlarm alarm;
};

struct RtcService RtcService;
u16 RtcServiceReady;

enum { RTC_TAG = 5, POLL_INTERVAL = 5000 };
enum { SUCCESS, BAD_COMMAND, BAD_MODE, BUSY, QUEUE_FULL };

#define RTC_BUFFER (SYSTEM_WORK->rtc)

void InitRtcDevice(void);
void WakeRtcMonitor(void *arg);
void RtcMonitor(void *arg);
void RtcWorker(void *arg);
void ReceiveRtcCommand(u32 tag, u32 data, int error);
void ReplyRtc(u32 command, u32 result);

enum RtcCommand {
    RESET = 0x0,
    HOUR_MODE = 0x1,
    READ_DATETIME = 0x10,
    READ_ALARM1 = 0x14,
    READ_ALARM2 = 0x15,
    READ_STATUS1 = 0x16,
    READ_STATUS2 = 0x17,
    READ_ADJUST = 0x18,
    READ_FREE = 0x19,
    WRITE_DATETIME = 0x20,
    WRITE_ALARM1 = 0x24,
    WRITE_ALARM2 = 0x25,
    WRITE_STATUS1 = 0x26,
    WRITE_STATUS2 = 0x27,
    WRITE_ADJUST = 0x28,
    WRITE_FREE = 0x29,
    NOTIFY_ALARM = 0x30
};

void InitRtcService(u32 priority)
{
    RtcServiceReady = 1;
    RtcService.busy = 1;
    InitRtcDevice();
    RtcService.busy = 0;
    Arm7InitPxi();
    Arm7SetPxiReceiveCallback(RTC_TAG, ReceiveRtcCommand);
    Arm7InitMessageQueue(&RtcService.queue, RtcService.messages, 4);
    Arm7CreateThread(&RtcService.worker, RtcWorker, 0,
                     RtcService.workerStack + sizeof(RtcService.workerStack),
                     sizeof(RtcService.workerStack), priority);
    Arm7WakeThread(&RtcService.worker);
    RtcService.waiters = 0;
    /* The monitor stack ends at the alarm record. / 监控线程栈顶与定时记录起点重合。 */
    Arm7CreateThread(&RtcService.monitor, RtcMonitor, 0, (u8 *)&RtcService.alarm,
                     sizeof(RtcService.monitorStack), priority - 1);
    Arm7WakeThread(&RtcService.monitor);
    if (!Arm7AlarmsReady())
        Arm7InitAlarms();
    Arm7CreateAlarm(&RtcService.alarm);
    Arm7SetPeriodicAlarm(&RtcService.alarm, Arm7GetTick(), POLL_INTERVAL, WakeRtcMonitor, 0);
}

void ReceiveRtcCommand(u32 tag, u32 data, int error)
{
    u16 command;

    if (error)
        return;
    command = (data & 0x7f00) >> 8;
    switch (command) {
    case RESET:
    case HOUR_MODE:
    case READ_DATETIME:
    case READ_ALARM1:
    case READ_ALARM2:
    case READ_STATUS1:
    case READ_STATUS2:
    case READ_ADJUST:
    case READ_FREE:
    case WRITE_DATETIME:
    case WRITE_ALARM1:
    case WRITE_ALARM2:
    case WRITE_STATUS1:
    case WRITE_STATUS2:
    case WRITE_ADJUST:
    case WRITE_FREE:
        if (RtcService.busy) {
            ReplyRtc(command, BUSY);
        } else {
            RtcService.busy = 1;
            RtcService.command = command;
            if (!Arm7SendMessage(&RtcService.queue, 0, 0))
                ReplyRtc(command, QUEUE_FULL);
        }
        break;
    default:
        ReplyRtc(command, BAD_COMMAND);
        break;
    }
}

void ReplyRtc(u32 command, u32 result)
{
    Arm7SendPxiWord(RTC_TAG, ((command << 8) & 0x7f00) | 0x8000 | (result & 0xff), 0);
}

static inline void FinishRtc(u32 command, u32 result)
{
    RtcService.busy = 0;
    ReplyRtc(command, result);
}

void RtcWorker(void *arg)
{
    void *message;
    volatile u8 *buffer = RTC_BUFFER;

    for (;;) {
        Arm7ReceiveMessage(&RtcService.queue, &message, MESSAGE_BLOCK);
        switch (RtcService.command) {
        case RESET:
            ResetRtc();
            FinishRtc(RESET, SUCCESS);
            break;
        case HOUR_MODE:
            SetRtcHourMode(((volatile struct Status1 *)buffer)->format24);
            FinishRtc(HOUR_MODE, SUCCESS);
            break;
        case READ_DATETIME:
            ReadRtcDateTimeRaw(buffer);
            FinishRtc(READ_DATETIME, SUCCESS);
            break;
        case READ_ALARM1:
            if (!ReadRtcAlarm1(buffer + 4)) {
                FinishRtc(READ_ALARM1, BAD_MODE);
                break;
            }
            FinishRtc(READ_ALARM1, SUCCESS);
            break;
        case READ_ALARM2:
            if (!ReadRtcAlarm2(buffer + 4)) {
                FinishRtc(READ_ALARM2, BAD_MODE);
                break;
            }
            FinishRtc(READ_ALARM2, SUCCESS);
            break;
        case READ_STATUS1:
            ReadRtcStatus1(buffer);
            FinishRtc(READ_STATUS1, SUCCESS);
            break;
        case READ_STATUS2:
            ReadRtcStatus2(buffer + 2);
            FinishRtc(READ_STATUS2, SUCCESS);
            break;
        case READ_ADJUST:
            ReadRtcAdjust(buffer + 4);
            FinishRtc(READ_ADJUST, SUCCESS);
            break;
        case READ_FREE:
            ReadRtcFree(buffer + 4);
            FinishRtc(READ_FREE, SUCCESS);
            break;
        case WRITE_DATETIME:
            WriteRtcDateTimeRaw(buffer);
            FinishRtc(WRITE_DATETIME, SUCCESS);
            break;
        case WRITE_ALARM1:
            if (!WriteRtcAlarm1(buffer + 4)) {
                FinishRtc(WRITE_ALARM1, BAD_MODE);
                break;
            }
            FinishRtc(WRITE_ALARM1, SUCCESS);
            break;
        case WRITE_ALARM2:
            if (!WriteRtcAlarm2(buffer + 4)) {
                FinishRtc(WRITE_ALARM2, BAD_MODE);
                break;
            }
            FinishRtc(WRITE_ALARM2, SUCCESS);
            break;
        case WRITE_STATUS1:
            WriteRtcStatus1(buffer);
            FinishRtc(WRITE_STATUS1, SUCCESS);
            break;
        case WRITE_STATUS2:
            WriteRtcStatus2(buffer + 2);
            FinishRtc(WRITE_STATUS2, SUCCESS);
            break;
        case WRITE_ADJUST:
            WriteRtcAdjust(buffer + 4);
            FinishRtc(WRITE_ADJUST, SUCCESS);
            break;
        case WRITE_FREE:
            WriteRtcFree(buffer + 4);
            FinishRtc(WRITE_FREE, SUCCESS);
            break;
        default:
            FinishRtc(RtcService.command, BAD_COMMAND);
            break;
        }
    }
}

void RtcMonitor(void *arg)
{
    struct Status1 status, last;
    struct Status2 control;
    int alarms;

    last.alarm1 = 0;
    last.alarm2 = 0;
    for (;;) {
        Arm7SleepThread(&RtcService.waiters);
        if (RtcService.busy)
            continue;
        ReadRtcStatus1(&status);
        /* Report a rising edge and disable the active alarm sources.
         * 检测到闹钟信号上升沿时，报告并关闭当前已触发的闹钟。 */
        if (status.alarm1 - last.alarm1 == 1 || status.alarm2 - last.alarm2 == 1) {
            ReadRtcStatus2(&control);
            alarms = 0;
            if (status.alarm1) {
                alarms |= 1;
                control.mode = 0;
            }
            if (status.alarm2) {
                alarms |= 2;
                control.alarm2 = 0;
            }
            WriteRtcStatus2(&control);
            ReplyRtc(NOTIFY_ALARM, alarms);
        }
        last = status;
    }
}

void WakeRtcMonitor(void *arg)
{
    Arm7WakeThreads(&RtcService.waiters);
}

void InitRtcDevice(void)
{
    struct Status1 status;
    struct Status2 control;

    ReadRtcStatus1(&status);
    ReadRtcStatus2(&control);
    /* Reset after power loss, low voltage or test mode. / 上电、低电压或测试模式下复位。 */
    if (status.powerOn || status.lowPower || control.test) {
        status.reset = 1;
        WriteRtcStatus1(&status);
    }
    SetRtcHourMode(1);
}
