#ifndef RTC_H
#define RTC_H

#include "types.h"

struct Date {
    u32 year, month, day;
    int weekday;
};

struct Time {
    u32 hour, minute, second;
};

/* Three bytes on the RTC bus, shared by both CPUs. / 两颗 CPU 共用的三字节闹钟格式。 */
union AlarmWord {
    u32 raw;
    struct {
        u32 weekday : 3;
        u32 : 4;
        u32 matchDay : 1;
        u32 hour : 6;
        u32 pm : 1;
        u32 matchHour : 1;
        u32 minute : 7;
        u32 matchMinute : 1;
    } fields;
};

struct Alarm {
    int weekday;
    u32 hour, minute, enabled;
};

typedef void (*RtcCallback)(int result, void *arg);
typedef void (*AlarmCallback)(void);

enum RtcResult {
    RTC_OK, RTC_BUSY, RTC_INVALID, RTC_SEND_FAILED, RTC_BAD_COMMAND,
    RTC_BAD_DATA, RTC_ERROR
};

int IsValidRtcDate(const struct Date *date);
int IsValidRtcTime(const struct Time *time);
int ReadRtcDateTime(struct Date *date, struct Time *time);
int WriteRtcDateTime(const struct Date *date, const struct Time *time);
int SetRtcAlarmEnabled(int channel, int *enabled);
int WriteRtcAlarm(int channel, const volatile struct Alarm *alarm);
void SetRtcAlarmCallback(AlarmCallback callback);
int WriteRtcAdjustment(const u8 *value);
void InitRtc(void);

#endif
