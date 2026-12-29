#include "nitro/mi.h"
#include "rtc.h"
#include "user_settings.h"

int DaysInMonth(u32 year, u32 month);
static long long ClockSeconds(const struct Date *date, const struct Time *time);

void ResetUserProfile(void)
{
    volatile u16 clear = 0;
    struct UserSettings *settings = USER_SETTINGS;
    MIi_CpuClear16(clear, &settings->profile, sizeof(settings->profile));
    settings->profile.birthday.month = 1;
    settings->profile.birthday.day = 1;

#if FW_REGION == INTL && FW_INTL_VERSION < 3
    settings->option10 = 0;
    settings->option11 = 0;
    settings->option15 = 0;
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    settings->options = settings->options & ~(1u << 10);
    settings->options = settings->options & ~(1u << 11);
    settings->options = settings->options & ~(1u << 15);
#endif
}

long long SetClockAndComputeOffset(const struct Date *date, const struct Time *time)
{
    struct Date previous;
    struct Time oldTime;
    long long oldSeconds;

    ReadRtcDateTime(&previous, &oldTime);
    WriteRtcDateTime(date, time);
    /* The settings screen changes the clock in whole minutes. Account for
     * the RTC year wrapping from 99 to 00 when the saved flag is set.
     * 旧时间按整分钟计。有相应标志时，处理 RTC 年份从 99 回到 00 的情况。 */
    oldTime.second = 0;
    if (previous.year < USER_SETTINGS->rtcYear && USER_SETTINGS->option14)
        previous.year += 100;
    USER_SETTINGS->rtcYear = date->year;
    oldSeconds = ClockSeconds(&previous, &oldTime);
    long long now = ClockSeconds(date, time);
    long long offset = USER_SETTINGS->rtcOffset;
    return now + offset - oldSeconds;
}

static long long ClockSeconds(const struct Date *date, const struct Time *time)
{
    u32 month;
    int days, leapDays = 0;
    long long seconds = time->second + (time->minute + time->hour * 60) * 60;

    days = date->day - 1;
    for (month = 1; month < date->month; month++)
        days += DaysInMonth(date->year, month);
    if (date->year != 0)
        leapDays = (date->year - 1) / 4 + 1;
    days += leapDays + date->year * 365;
    /* The original converts the 32-bit day product to a signed value before adding.
     * 原实现先按 32 位计算天数对应的秒数，再符号扩展后相加。 */
    return seconds + (int)((u32)days * 86400);
}
