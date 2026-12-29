#include "rtc.h"
#include "system_work.h"

#define RTC_TAG 5

struct RtcDateWord {
    u32 year : 8;
    u32 month : 5;
    u32 : 3;
    u32 day : 6;
    u32 : 2;
    u32 weekday : 3;
};

struct RtcTimeWord {
    u32 hour : 6;
    u32 pm : 1;
    u32 : 1;
    u32 minute : 7;
    u32 : 1;
    u32 second : 7;
};

struct RtcRequest {
    int busy;
    RtcCallback callback;
    void *first;
    void *second;
    void *arg;
    int operation;
    int step;
    AlarmCallback alarm;
    int result;
};

void SetRtcResult(int result, void *arg);
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    int EncodeRtcTime(const struct Time *time, u32 *out);
    int EncodeRtcDate(const struct Date *date, u32 *out);
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    void EncodeRtcTime(const struct Time *time, u32 *out);
    void EncodeRtcDate(const struct Date *date, u32 *out);
#endif
union AlarmWord EncodeRtcAlarm(const volatile struct Alarm *alarm);
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    int IsValidRtcAlarm(const volatile struct Alarm *alarm);
#endif
u32 EncodeBcd(u32 value);
u32 DecodeBcd(u32 value);

enum RtcOperation {
    RTC_READ_DATETIME = 2,
    RTC_WRITE_DATETIME = 5,
    RTC_READ_ENABLE1, RTC_READ_ENABLE2, RTC_READ_ALARM,
    RTC_SET_ALARM1 = 9, RTC_SET_ALARM2,
    RTC_WRITE_ALARM1, RTC_WRITE_ALARM2,
    RTC_WRITE_ADJUST = 15
};

void WaitRtc(void);
void ReceiveRtcReply(u32 tag, u32 data, int error);
int SendRtcCommand(u32 command);

int RequestAdjustmentWrite(void);
int RequestStatusWrite(void);
int RequestStatusRead(void);
int RequestAlarm2Write(void);
int RequestAlarm1Write(void);
int RequestDateTimeWrite(void);
int RequestDateTimeRead(void);

struct RtcStatus {
    u16 mode : 4;
    u16 : 2;
    u16 alarm2 : 1;
};

/* ARM7 and ARM9 share eight bytes of RTC data.
 * ARM7 与 ARM9 复用同一块 8 字节缓冲区传递时钟数据。 */
#define RTC_BUFFER (SYSTEM_WORK->rtc)
#define RTC_STATUS ((volatile struct RtcStatus *)(RTC_BUFFER + 2))
#define RTC_ALARM ((volatile union AlarmWord *)(RTC_BUFFER + 4))
#define RTC_DATE_RAW (*(volatile u32 *)RTC_BUFFER)
#define RTC_DATE (*(volatile struct RtcDateWord *)RTC_BUFFER)
#define RTC_TIME (*(volatile struct RtcTimeWord *)(RTC_BUFFER + 4))
#define RTC_ADJUST ((volatile u8 *)(RTC_BUFFER + 4))

u16 RtcInitialized;
struct RtcRequest RtcRequest;

u32 Arm9DisableIrqReturnPriorMask(void);
u32 Arm9RestoreIrqMask(u32 mask);
void InitPxi(void);
void Arm9SetPxiReceiveCallback(u32 tag, void (*callback)(u32, u32, int));
int IsPxiCallbackReady(u32 tag, u32 cpu);
int SendPxiWord(u32 tag, u32 data, int error);

int RequestDateTimeRead(void)
{
    return SendRtcCommand(0x10);
}

int RequestDateTimeWrite(void)
{
    return SendRtcCommand(0x20);
}

int RequestAlarm1Write(void)
{
    return SendRtcCommand(0x24);
}

int RequestAlarm2Write(void)
{
    return SendRtcCommand(0x25);
}

int RequestStatusRead(void)
{
    return SendRtcCommand(0x17);
}

int RequestStatusWrite(void)
{
    return SendRtcCommand(0x27);
}

int RequestAdjustmentWrite(void)
{
    return SendRtcCommand(0x28);
}

int SendRtcCommand(u32 command)
{
    if (SendPxiWord(RTC_TAG, (command << 8) & 0x7f00, 0) < 0)
        return 0;
    return 1;
}

void InitRtc(void)
{
    if (!RtcInitialized) {
        RtcInitialized = 1;
        RtcRequest.busy = 0;
        RtcRequest.callback = 0;
        RtcRequest.alarm = 0;
        RtcRequest.first = 0;
        RtcRequest.second = 0;
        InitPxi();
        while (!IsPxiCallbackReady(RTC_TAG, 1)) {}
        Arm9SetPxiReceiveCallback(RTC_TAG, ReceiveRtcReply);
    }
}

int ReadRtcDateTimeAsync(struct Date *date, struct Time *time, RtcCallback callback, void *arg)
{
    u32 mask;

    mask = Arm9DisableIrqReturnPriorMask();
    if (RtcRequest.busy) {
        Arm9RestoreIrqMask(mask);
        return RTC_BUSY;
    }
    RtcRequest.busy = 1;
    Arm9RestoreIrqMask(mask);
    RtcRequest.operation = RTC_READ_DATETIME;
    RtcRequest.step = 0;
    RtcRequest.first = date;
    RtcRequest.second = time;
    RtcRequest.callback = callback;
    RtcRequest.arg = arg;
    if (RequestDateTimeRead())
        return RTC_OK;
    return RTC_SEND_FAILED;
}

int ReadRtcDateTime(struct Date *date, struct Time *time)
{
    RtcRequest.result = ReadRtcDateTimeAsync(date, time, SetRtcResult, 0);
    if (RtcRequest.result == RTC_OK)
        WaitRtc();
    return RtcRequest.result;
}

int WriteRtcDateTimeAsync(const struct Date *date, const struct Time *time, RtcCallback callback, void *arg)
{
    u32 mask;

#if FW_REGION == INTL && FW_INTL_VERSION < 3
    if (!EncodeRtcDate(date, (u32 *)RTC_BUFFER))
        return RTC_INVALID;
    if (!EncodeRtcTime(time, (u32 *)(RTC_BUFFER + 4)))
        return RTC_INVALID;
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    EncodeRtcDate(date, (u32 *)RTC_BUFFER);
    EncodeRtcTime(time, (u32 *)(RTC_BUFFER + 4));
#endif

    mask = Arm9DisableIrqReturnPriorMask();
    if (RtcRequest.busy) {
        Arm9RestoreIrqMask(mask);
        return RTC_BUSY;
    }
    RtcRequest.busy = 1;
    Arm9RestoreIrqMask(mask);
    RtcRequest.operation = RTC_WRITE_DATETIME;
    RtcRequest.step = 0;
    RtcRequest.callback = callback;
    RtcRequest.arg = arg;
    if (RequestDateTimeWrite())
        return RTC_OK;
    return RTC_SEND_FAILED;
}

int WriteRtcDateTime(const struct Date *date, const struct Time *time)
{
    RtcRequest.result = WriteRtcDateTimeAsync(date, time, SetRtcResult, 0);
    if (RtcRequest.result == RTC_OK)
        WaitRtc();
    return RtcRequest.result;
}

int WriteRtcAdjustmentAsync(const u8 *value, RtcCallback callback, void *arg)
{
    u32 mask;

    *RTC_ADJUST = *value;
    mask = Arm9DisableIrqReturnPriorMask();
    if (RtcRequest.busy) {
        Arm9RestoreIrqMask(mask);
        return RTC_BUSY;
    }
    RtcRequest.busy = 1;
    Arm9RestoreIrqMask(mask);
    RtcRequest.operation = RTC_WRITE_ADJUST;
    RtcRequest.step = 0;
    RtcRequest.callback = callback;
    RtcRequest.arg = arg;
    if (RequestAdjustmentWrite())
        return RTC_OK;
    return RTC_SEND_FAILED;
}

int WriteRtcAdjustment(const u8 *value)
{
    RtcRequest.result = WriteRtcAdjustmentAsync(value, SetRtcResult, 0);
    if (RtcRequest.result == RTC_OK)
        WaitRtc();
    return RtcRequest.result;
}

void SetRtcAlarmCallback(AlarmCallback callback)
{
    RtcRequest.alarm = callback;
}

int SetRtcAlarmEnabledAsync(int channel, int *enabled, RtcCallback callback, void *arg)
{
    u32 mask;

#if FW_REGION == INTL && FW_INTL_VERSION < 3
    if (channel >= 2)
        return RTC_INVALID;
    if (*enabled > 1)
        return RTC_INVALID;
#endif
    mask = Arm9DisableIrqReturnPriorMask();
    if (RtcRequest.busy) {
        Arm9RestoreIrqMask(mask);
        return RTC_BUSY;
    }
    RtcRequest.busy = 1;
    Arm9RestoreIrqMask(mask);
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    switch (channel) {
    case 0:
        RtcRequest.operation = RTC_SET_ALARM1;
        break;
    case 1:
        RtcRequest.operation = RTC_SET_ALARM2;
        break;
    }
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    if (channel == 0) {
        RtcRequest.operation = RTC_SET_ALARM1;
    } else {
        RtcRequest.operation = RTC_SET_ALARM2;
    }
#endif
    RtcRequest.step = 0;
    RtcRequest.first = enabled;
    RtcRequest.callback = callback;
    RtcRequest.arg = arg;
    if (RequestStatusRead())
        return RTC_OK;
    return RTC_SEND_FAILED;
}

int SetRtcAlarmEnabled(int channel, int *enabled)
{
    RtcRequest.result = SetRtcAlarmEnabledAsync(channel, enabled, SetRtcResult, 0);
    if (RtcRequest.result == RTC_OK)
        WaitRtc();
    return RtcRequest.result;
}

int WriteRtcAlarmAsync(int channel, const volatile struct Alarm *alarm, RtcCallback callback, void *arg)
{
    u32 mask;
    int sent = 0;

#if FW_REGION == INTL && FW_INTL_VERSION < 3
    if (channel >= 2)
        return RTC_INVALID;
    if (!IsValidRtcAlarm(alarm))
        return RTC_INVALID;
#endif
    mask = Arm9DisableIrqReturnPriorMask();
    if (RtcRequest.busy) {
        Arm9RestoreIrqMask(mask);
        return RTC_BUSY;
    }
    RtcRequest.busy = 1;
    Arm9RestoreIrqMask(mask);
    RtcRequest.step = 0;
    RtcRequest.callback = callback;
    RtcRequest.arg = arg;
    *(union AlarmWord *)(RTC_BUFFER + 4) = EncodeRtcAlarm(alarm);
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    switch (channel) {
    case 0:
        RtcRequest.operation = RTC_WRITE_ALARM1;
        sent = RequestAlarm1Write();
        break;
    case 1:
        RtcRequest.operation = RTC_WRITE_ALARM2;
        sent = RequestAlarm2Write();
        break;
    }
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    if (channel == 0) {
        RtcRequest.operation = RTC_WRITE_ALARM1;
        sent = RequestAlarm1Write();
    } else {
        RtcRequest.operation = RTC_WRITE_ALARM2;
        sent = RequestAlarm2Write();
    }
#endif
    if (sent)
        return RTC_OK;
    return RTC_SEND_FAILED;
}

int WriteRtcAlarm(int channel, const volatile struct Alarm *alarm)
{
    RtcRequest.result = WriteRtcAlarmAsync(channel, alarm, SetRtcResult, 0);
    if (RtcRequest.result == RTC_OK)
        WaitRtc();
    return RtcRequest.result;
}

static inline void CompleteRtc(int result)
{
    RtcCallback callback;

    if (RtcRequest.busy)
        RtcRequest.busy = 0;
    callback = RtcRequest.callback;
    if (callback) {
        RtcRequest.callback = 0;
        callback(result, RtcRequest.arg);
    }
}

static inline void WriteRtcStatus(int *result)
{
    if (!RequestStatusWrite()) {
        RtcRequest.step = 0;
        *result = RTC_SEND_FAILED;
    }
}

void ReceiveRtcReply(u32 tag, u32 data, int error)
{
    int result;
    u32 status;
    u8 command;

    if (error) {
        if (RtcRequest.step)
            RtcRequest.step = 0;
        CompleteRtc(RTC_ERROR);
        return;
    }

    status = data & 0xff;
    command = (data & 0x7f00) >> 8;
    /* An alarm notification is independent of the pending request.
     * 闹钟通知独立于正在等待的读写请求。 */
    if (command == 0x30) {
        if (RtcRequest.alarm)
            RtcRequest.alarm();
        return;
    }

    if (status == 0) {
        result = RTC_OK;
        switch (RtcRequest.operation) {
        case RTC_READ_DATETIME: {
            struct Date *date = RtcRequest.first;
            struct Time *time;

            date->year = DecodeBcd(RTC_DATE_RAW & 0xff);
            date->month = DecodeBcd(RTC_DATE.month);
            date->day = DecodeBcd(RTC_DATE.day);
            date->weekday = RTC_DATE.weekday;
            time = RtcRequest.second;
            time->hour = DecodeBcd(RTC_TIME.hour);
            time->minute = DecodeBcd(RTC_TIME.minute);
            time->second = DecodeBcd(RTC_TIME.second);
            break;
        }
        case RTC_READ_ENABLE1: {
            int *enabled = RtcRequest.first;
            if (RTC_STATUS->mode == 4)
                *enabled = 1;
            else
                *enabled = 0;
            break;
        }
        case RTC_READ_ENABLE2: {
            int *enabled = RtcRequest.first;
            if (RTC_STATUS->alarm2)
                *enabled = 1;
            else
                *enabled = 0;
            break;
        }
        case RTC_READ_ALARM: {
        #if FW_REGION == INTL && FW_INTL_VERSION < 3
            struct Alarm *alarm = RtcRequest.first;
        #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
            volatile struct Alarm *alarm = RtcRequest.first;
        #endif

            alarm->weekday = RTC_ALARM->fields.weekday;
            alarm->hour = DecodeBcd(RTC_ALARM->fields.hour);
            alarm->minute = DecodeBcd(RTC_ALARM->fields.minute);
            alarm->enabled = 0;

        #if FW_REGION == INTL && FW_INTL_VERSION < 3
            if (RTC_ALARM->fields.matchDay)
                alarm->enabled += 1;
            if (RTC_ALARM->fields.matchHour)
                alarm->enabled += 2;
            if (RTC_ALARM->fields.matchMinute)
                alarm->enabled += 4;
        #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
            if (RTC_ALARM->fields.matchDay)
                alarm->enabled = alarm->enabled + 1;
            if (RTC_ALARM->fields.matchHour)
                alarm->enabled = alarm->enabled + 2;
            if (RTC_ALARM->fields.matchMinute)
                alarm->enabled = alarm->enabled + 4;
        #endif

            break;
        }
        /* Read the status first. Write it back only when the mode changes.
         * 先读状态，闹钟模式有变化才发起第二次写入。 */
        case RTC_SET_ALARM1:
            if (!RtcRequest.step) {
                if (*(int *)RtcRequest.first == 1) {
                    if (RTC_STATUS->mode != 4) {
                        RtcRequest.step++;
                        RTC_STATUS->mode = 4;
                        WriteRtcStatus(&result);
                    }
                } else if (RTC_STATUS->mode) {
                    RtcRequest.step++;
                    RTC_STATUS->mode = 0;
                    WriteRtcStatus(&result);
                }
            } else {
                RtcRequest.step = 0;
            }
            break;
        case RTC_SET_ALARM2:
            if (!RtcRequest.step) {
                if (*(int *)RtcRequest.first == 1) {
                    if (!RTC_STATUS->alarm2) {
                        RtcRequest.step++;
                        RTC_STATUS->alarm2 = 1;
                        WriteRtcStatus(&result);
                    }
                } else if (RTC_STATUS->alarm2) {
                    RtcRequest.step++;
                    RTC_STATUS->alarm2 = 0;
                    WriteRtcStatus(&result);
                }
            } else {
                RtcRequest.step = 0;
            }
            break;
        case RTC_WRITE_DATETIME:
        case RTC_WRITE_ALARM1:
        case RTC_WRITE_ALARM2:
        case 13:
        case 14:
        case RTC_WRITE_ADJUST:
            break;
        default:
            result = RTC_BAD_COMMAND;
            RtcRequest.step = 0;
            break;
        }
    } else {
        RtcRequest.step = 0;
        switch (status) {
        case 1:
            result = RTC_BAD_COMMAND;
            break;
        case 2:
            result = RTC_BAD_DATA;
            break;
        case 3:
            result = RTC_BUSY;
            break;
        case 4:
        default:
            result = RTC_ERROR;
            break;
        }
    }

    if (!RtcRequest.step)
        CompleteRtc(result);
}

u32 DecodeBcd(u32 value)
{
    int i;
    u32 result = 0, place;

    for (i = 0; i < 8; i++) {
        if (((value >> (4 * i)) & 15) >= 10)
            return 0;
    }
    for (i = 0, place = 1; i < 8; i++, place *= 10)
        result += place * ((value >> (4 * i)) & 15);
    return result;
}

u32 EncodeBcd(u32 value)
{
    int i;
    u32 result = 0;

    if (value > 99999999)
        return result;
    for (i = 0; i < 8; i++) {
        result += (value % 10) << (4 * i);
        value /= 10;
    }
    return result;
}

#if FW_REGION == INTL && FW_INTL_VERSION < 3
int IsValidRtcAlarm(const volatile struct Alarm *alarm)
{
    if (alarm->weekday >= 7)
        return 0;
    if (alarm->hour >= 24)
        return 0;
    if (alarm->minute >= 60)
        return 0;
    return !(alarm->enabled & ~7UL);
}
#endif

union AlarmWord EncodeRtcAlarm(const volatile struct Alarm *alarm)
{
    union AlarmWord out;

    out.raw = 0;
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    if (!IsValidRtcAlarm(alarm))
        return out;
#endif
    out.fields.weekday = alarm->weekday;
    if (alarm->hour >= 12)
        out.fields.pm = 1;
    out.fields.hour = EncodeBcd(alarm->hour);
    out.fields.minute = EncodeBcd(alarm->minute);
    if (alarm->enabled & 1)
        out.fields.matchDay = 1;
    if (alarm->enabled & 2)
        out.fields.matchHour = 1;
    if (alarm->enabled & 4)
        out.fields.matchMinute = 1;
    return out;
}

#if FW_REGION == INTL && FW_INTL_VERSION < 3
int EncodeRtcDate(const struct Date *date, u32 *out)
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
void EncodeRtcDate(const struct Date *date, u32 *out)
#endif
{
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    if (date->year >= 100)
        return 0;
    if (date->month < 1 || date->month > 12)
        return 0;
    if (date->day < 1 || date->day > 31)
        return 0;
    if (date->weekday >= 7)
        return 0;
#endif

    *out = EncodeBcd(date->year);
    *out = (*out & ~(31UL << 8)) | ((EncodeBcd(date->month) & 31) << 8);
    *out = (*out & ~(63UL << 16)) | ((EncodeBcd(date->day) & 63) << 16);
    *out = (*out & ~(7UL << 24)) | ((date->weekday & 7UL) << 24);
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    return 1;
#endif
}

#if FW_REGION == INTL && FW_INTL_VERSION < 3
int EncodeRtcTime(const struct Time *time, u32 *out)
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
void EncodeRtcTime(const struct Time *time, u32 *out)
#endif
{
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    if (time->hour >= 24)
        return 0;
    if (time->minute >= 60)
        return 0;
    if (time->second >= 60)
        return 0;
#endif

    if (time->hour >= 12)
        *out |= 0x40;
    else
        *out &= ~0x40;
    *out = (*out & ~63UL) | (EncodeBcd(time->hour) & 63);
    *out = (*out & ~(127UL << 8)) | ((EncodeBcd(time->minute) & 127) << 8);
    *out = (*out & ~(127UL << 16)) | ((EncodeBcd(time->second) & 127) << 16);
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    return 1;
#endif
}

void SetRtcResult(int result, void *arg)
{
    RtcRequest.result = result;
}
