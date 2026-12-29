#include "nitro/mi.h"
#include "rtc.h"
#include "lid.h"
#include "system_frame.h"

struct Vibration {
    u32 flags;
    int frame;
    int pattern;
};

enum {
    VIB_ACTIVE = 1,
    VIB_PAUSED = 2,
    VIB_PLAY_ONCE = 4
};

volatile struct Vibration Vibration;
struct Time CachedTime;
struct Date CachedDate;

/* One motor bit per frame, low bit first. / 每帧取一位控制振动马达，从低位开始。 */
const u32 VibrationPatterns[] = { 0x00000303, 0x00000007, 0x0fff0fff, 0x000001c7 };

void RefreshClock(void);
void InitVibrationDriver(void);
#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    void UpdateChatBufferProcessor(void);
#endif
int SetVibrationMotor(u16 enabled);
void UpdateVibration(void);

int GetWeekday(int year, int month, int day)
{
    if (month == 1 || month == 2) {
        year--;
        month += 12;
    }
    return (day + (year / 400 + (year + year / 4 - year / 100) + (13 * month + 8) / 5)) % 7;
}

void RefreshClock(void)
{
    /* Sample on every twentieth frame. / 帧计数为 20 的倍数时才读取 RTC。 */
    if (GetFrameState()->frame % 20 == 0) {
        if (ReadRtcDateTime(&CachedDate, &CachedTime) != RTC_OK) {
            CachedDate.year = 0;
            CachedDate.month = 1;
            CachedDate.day = 1;
            CachedDate.weekday = 0;
            CachedTime.hour = 0;
            CachedTime.minute = 0;
            CachedTime.second = 0;
        }
    }
}

void ReadCurrentTime(struct Time *time)
{
    RefreshClock();
    *time = CachedTime;
}

void ReadCurrentDate(struct Date *date)
{
    RefreshClock();
    *date = CachedDate;
}

void InitVibration(void)
{
    MI_CpuFill8((void *)&Vibration, 0, sizeof(Vibration));
    InitVibrationDriver();
}

/* One bit per frame, starting at bit 0. / 从最低位开始，每帧读取一个震动开关位。 */
void UpdateVibration(void)
{
    if ((Vibration.flags & VIB_ACTIVE) == VIB_ACTIVE &&
        (Vibration.flags & VIB_PAUSED) != VIB_PAUSED) {
        SetVibrationMotor((VibrationPatterns[Vibration.pattern] >> Vibration.frame) & 1);
        Vibration.frame++;
        if (Vibration.frame >= 32 && (Vibration.flags & VIB_PLAY_ONCE) == VIB_PLAY_ONCE)
            StopVibration();
        else
            Vibration.frame %= 32;
    } else {
        SetVibrationMotor(0);
    }
}

void StartVibration(int pattern, int playOnce)
{
    if ((playOnce && Vibration.pattern != pattern) || (Vibration.flags & VIB_ACTIVE) != VIB_ACTIVE) {
        Vibration.frame = 0;
        Vibration.flags |= VIB_ACTIVE;
    }
    if (playOnce)
        Vibration.flags |= VIB_PLAY_ONCE;
    else
        Vibration.flags &= ~VIB_PLAY_ONCE;
    Vibration.pattern = pattern;
}

void StopVibration(void)
{
    Vibration.flags &= ~VIB_ACTIVE;
    SetVibrationMotor(0);
}

void PauseVibration(void)
{
    Vibration.flags |= VIB_PAUSED;
    SetVibrationMotor(0);
}

void ResumeVibration(void)
{
    Vibration.flags &= ~VIB_PAUSED;
}

void UpdateSystemFrame(void)
{
    UpdateLidAndSleepState();
    UpdateVibration();
#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    UpdateChatBufferProcessor();
#endif
    GetFrameState()->frame++;
}
