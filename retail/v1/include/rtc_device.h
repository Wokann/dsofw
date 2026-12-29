#ifndef RTC_DEVICE_H
#define RTC_DEVICE_H

#include "rtc.h"

struct Status1 {
    u16 reset : 1, format24 : 1, : 2, alarm1 : 1, alarm2 : 1, lowPower : 1, powerOn : 1;
};

struct Status2 {
    u16 mode : 4, : 2, alarm2 : 1, test : 1;
};

enum { RTC_WRITE = 0x06, RTC_READ = 0x86 };

void TransferRtc(u32 direction, u32 reg, volatile void *data, u32 length);
void ResetRtc(void);
void SetRtcHourMode(u16 format24);
void ReadRtcStatus1(volatile void *out);
void ReadRtcStatus2(volatile void *out);
void WriteRtcStatus1(const volatile void *data);
void WriteRtcStatus2(const volatile void *data);
void ReadRtcDateTimeRaw(volatile void *data);
int ReadRtcAlarm1(volatile void *data);
int ReadRtcAlarm2(volatile void *data);
void ReadRtcAdjust(volatile void *data);
void ReadRtcFree(volatile void *data);
void WriteRtcDateTimeRaw(const volatile void *data);
int WriteRtcAlarm1(const volatile void *data);
int WriteRtcAlarm2(const volatile void *data);
void WriteRtcAdjust(const volatile void *data);
void WriteRtcFree(const volatile void *data);

#endif
