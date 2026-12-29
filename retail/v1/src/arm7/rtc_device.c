#include "rtc_device.h"
#include "arm7_keys.h"

enum {
    STATUS1 = 0x00, ALARM1 = 0x10, DATE_TIME = 0x20, ADJUST = 0x30,
    STATUS2 = 0x40, ALARM2 = 0x50, FREE = 0x70, ALARM_MODE = 4
};

void ConvertAlarmTo12(union AlarmWord *alarm);
void ConvertAlarmTo24(union AlarmWord *alarm);

void ResetRtc(void)
{
    struct Status1 status;

    Arm7SetRcntMode(RCNT_GPIO);
    /* Only the reset bit is defined for this write. / 这次写入只设置复位位。 */
    status.reset = 1;
    TransferRtc(RTC_WRITE, STATUS1, &status, 1);
}

void SetRtcHourMode(u16 format24)
{
    struct Status1 status;
    union AlarmWord alarm;
    u32 mode = format24 & 1UL;

    /* V1 only switches to 24-hour mode. / V1 只处理切换到 24 小时制的请求。 */
    if ((u16)mode != 1)
        return;
    ReadRtcStatus1(&status);
    if (status.format24 == (u16)mode)
        return;
    status.format24 = (u16)(format24 & 1);
    WriteRtcStatus1(&status);

    TransferRtc(RTC_READ, ALARM1, &alarm, 3);
    if (!(u16)(format24 & 1))
        ConvertAlarmTo12(&alarm);
    else
        ConvertAlarmTo24(&alarm);
    TransferRtc(RTC_WRITE, ALARM1, &alarm, 3);

    TransferRtc(RTC_READ, ALARM2, &alarm, 3);
    if (!(u16)mode)
        ConvertAlarmTo12(&alarm);
    else
        ConvertAlarmTo24(&alarm);
    TransferRtc(RTC_WRITE, ALARM2, &alarm, 3);
}

void ReadRtcDateTimeRaw(volatile void *data)
{
    Arm7SetRcntMode(RCNT_GPIO);
    TransferRtc(RTC_READ, DATE_TIME, data, 7);
}

void WriteRtcDateTimeRaw(const volatile void *data)
{
    Arm7SetRcntMode(RCNT_GPIO);
    TransferRtc(RTC_WRITE, DATE_TIME, (volatile void *)data, 7);
}

/* Only alarm mode exposes all three bytes. / 闹钟模式下才能访问全部三个字节。 */
int ReadRtcAlarm1(volatile void *data)
{
    struct Status2 status;

    ReadRtcStatus2(&status);
    if (status.mode == ALARM_MODE) {
        TransferRtc(RTC_READ, ALARM1, data, 3);
        return 1;
    }
    return 0;
}

int WriteRtcAlarm1(const volatile void *data)
{
    struct Status2 status;

    ReadRtcStatus2(&status);
    if (status.mode == ALARM_MODE) {
        TransferRtc(RTC_WRITE, ALARM1, (volatile void *)data, 3);
        return 1;
    }
    return 0;
}

int ReadRtcAlarm2(volatile void *data)
{
    struct Status2 status;

    ReadRtcStatus2(&status);
    if (status.alarm2) {
        TransferRtc(RTC_READ, ALARM2, data, 3);
        return 1;
    }
    return 0;
}

int WriteRtcAlarm2(const volatile void *data)
{
    struct Status2 status;

    ReadRtcStatus2(&status);
    if (status.alarm2) {
        TransferRtc(RTC_WRITE, ALARM2, (volatile void *)data, 3);
        return 1;
    }
    return 0;
}

void ReadRtcStatus1(volatile void *data)
{
    Arm7SetRcntMode(RCNT_GPIO);
    TransferRtc(RTC_READ, STATUS1, data, 1);
}

void WriteRtcStatus1(const volatile void *data)
{
    Arm7SetRcntMode(RCNT_GPIO);
    TransferRtc(RTC_WRITE, STATUS1, (volatile void *)data, 1);
}

void ReadRtcStatus2(volatile void *data)
{
    Arm7SetRcntMode(RCNT_GPIO);
    TransferRtc(RTC_READ, STATUS2, data, 1);
}

void WriteRtcStatus2(const volatile void *data)
{
    Arm7SetRcntMode(RCNT_GPIO);
    TransferRtc(RTC_WRITE, STATUS2, (volatile void *)data, 1);
}

void ReadRtcAdjust(volatile void *data)
{
    Arm7SetRcntMode(RCNT_GPIO);
    TransferRtc(RTC_READ, ADJUST, data, 1);
}

void WriteRtcAdjust(const volatile void *data)
{
    Arm7SetRcntMode(RCNT_GPIO);
    TransferRtc(RTC_WRITE, ADJUST, (volatile void *)data, 1);
}

void ReadRtcFree(volatile void *data)
{
    Arm7SetRcntMode(RCNT_GPIO);
    TransferRtc(RTC_READ, FREE, data, 1);
}

void WriteRtcFree(const volatile void *data)
{
    Arm7SetRcntMode(RCNT_GPIO);
    TransferRtc(RTC_WRITE, FREE, (volatile void *)data, 1);
}

/* Hours use packed BCD. Crossing the decimal carry changes the adjustment.
 * 小时用压缩 BCD 表示，跨十位进位时加减量随之改变。 */
void ConvertAlarmTo12(union AlarmWord *alarm)
{
    switch (alarm->fields.hour) {
    case 0x00: case 0x01: case 0x02: case 0x03:
    case 0x04: case 0x05: case 0x06: case 0x07:
    case 0x08: case 0x09: case 0x10: case 0x11:
        alarm->fields.pm = 0;
        break;
    case 0x12: case 0x13: case 0x14: case 0x15:
    case 0x16: case 0x17: case 0x18: case 0x19:
    case 0x22: case 0x23:
        alarm->fields.pm = 1;
        alarm->fields.hour -= 0x12;
        break;
    case 0x20: case 0x21:
        alarm->fields.pm = 1;
        alarm->fields.hour -= 0x18;
        break;
    default:
        alarm->fields.pm = 0;
        alarm->fields.hour = 0;
        break;
    }
}

void ConvertAlarmTo24(union AlarmWord *alarm)
{
    switch (alarm->fields.hour) {
    case 0x00: case 0x01: case 0x02: case 0x03:
    case 0x04: case 0x05: case 0x06: case 0x07:
    case 0x10: case 0x11:
        if (alarm->fields.pm)
            alarm->fields.hour += 0x12;
        break;
    case 0x08: case 0x09:
        if (alarm->fields.pm)
            alarm->fields.hour += 0x18;
        break;
    case 0x12: case 0x13: case 0x14: case 0x15:
    case 0x16: case 0x17: case 0x18: case 0x19:
    case 0x20: case 0x21: case 0x22: case 0x23:
        alarm->fields.pm = 1;
        break;
    default:
        alarm->fields.pm = 0;
        alarm->fields.hour = 0;
        break;
    }
}
