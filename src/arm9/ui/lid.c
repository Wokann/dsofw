#include "backlight.h"
#include "sound_runtime.h"
#include "lid.h"
#include "alarm_ui.h"
#include "system_frame.h"
#ifdef EXTEND_HOTPLUG
#include "menu_cards.h"
#include "boot_transfer.h"
#endif

enum {
    ALARM_ACTIVE = 1,
    ALARM_PENDING = 2,
    ALARM_BLOCKED = 0x10,
    SLEEPING = 0x40,
    LID_OPENED = 1 << 8,
    LID_CLOSED = 1 << 9
};

#define EXT_KEYS (*(volatile u16 *)0x027fffa8)
#define SUB_DISPLAY (*(volatile u32 *)0x04001000)
#define BOOT_EVENTS (*(volatile u32 *)0x027ff890)
#define LID_SWITCH 0x8000

volatile u32 LidAndSleepState;
LidCallback AfterSleepCallbackSlot;
int WakeAlarmEnabled;
LidCallback BeforeSleepCallbackSlot;
struct Alarm WakeAlarm;
LidCallback LidOpenedCallbackSlot;

u32 Arm9DisableIrqReturnPriorMask(void);
u32 Arm9RestoreIrqMask(u32 mask);
void DisableMainDisplay(void);
void EnableMainDisplay(void);
void EnterSleep(u32 triggers, u32 keyMode, u32 keys);
void WaitForIrq(int clear, u32 mask);
void WaitForCardId(void);
int PollCardChange(void);
int WasSlot2Removed(void);
int RequestPowerOff(void);
void HaltUntilReset(void);

static inline int HadSlot2AtBoot(void)
{
    if (BOOT_EVENTS & 1)
        return 1;
    return 0;
}

void InitLidAndSleepState(void)
{
    LidAndSleepState = 0;
    BeforeSleepCallbackSlot = 0;
    AfterSleepCallbackSlot = 0;
    WakeAlarmEnabled = 0;
    SetRtcAlarmEnabled(0, &WakeAlarmEnabled);
    SetRtcAlarmEnabled(1, &WakeAlarmEnabled);
}

enum Backlight { OFF, ON };

static inline enum Backlight GetLidBacklight(void)
{
    if ((EXT_KEYS & LID_SWITCH) >> 15)
        return OFF;
    return ON;
}

void UpdateLidAndSleepState(void)
{
    int closed = (EXT_KEYS & LID_SWITCH) >> 15;
    int wasClosed = (LidAndSleepState & LID_CLOSED) == LID_CLOSED;

    /* Only a closed-to-open transition raises this flag. / 仅从合盖变为开盖时置位。 */
    if (~closed & (closed ^ wasClosed))
        LidAndSleepState |= LID_OPENED;
    else
        LidAndSleepState &= ~LID_OPENED;
    if (closed)
        LidAndSleepState |= LID_CLOSED;
    else
        LidAndSleepState &= ~LID_CLOSED;

    if ((LidAndSleepState & ALARM_PENDING) != ALARM_PENDING && ((EXT_KEYS & LID_SWITCH) >> 15)) {
        LidAndSleepState |= SLEEPING;
        SuspendSoundPlayback();
        if (BeforeSleepCallbackSlot)
            BeforeSleepCallbackSlot();
        WaitForCardId();

    #if FW_REGION == INTL && FW_INTL_VERSION < 3
        StopVibration();
        DisableMainDisplay();
        SUB_DISPLAY &= ~0x10000UL;
        EnterSleep(((LidAndSleepState & ALARM_ACTIVE) == ALARM_ACTIVE ? 2 : 0) | 4, 0, 0);
        WaitForIrq(10, 1);
    #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
        WaitForIrq(1, 1);
        StopVibration();
        DisableMainDisplay();
        SUB_DISPLAY &= ~0x10000UL;
        WaitForIrq(1, 1);
        EnterSleep(((LidAndSleepState & ALARM_ACTIVE) == ALARM_ACTIVE ? 2 : 0) | 4, 0, 0);
        WaitForIrq(1, 1);
        WaitForIrq(1, 1);
    #endif

        EnableMainDisplay();
        SUB_DISPLAY |= 0x10000;
    } else if (GetFrameState()->backlightEnabled && GetFrameState()->backlightOn) {
    #if defined(NTR)
        SetBacklight(2, GetLidBacklight());
    #elif defined(USG)
        if (!GetFrameState()->bootSlot2) {
            if ((EXT_KEYS & LID_SWITCH) >> 15)
                SetBacklight(2, 0);
            else
                RestoreBacklight();
        }
    #endif
    }

    /* Execution resumes here after waking. / 唤醒后继续处理事件和回调。 */
    if ((LidAndSleepState & SLEEPING) == SLEEPING) {
    #ifdef EXTEND_HOTPLUG
        if (MenuCardsActive) {
            RecheckMenuSlot1();
            RecheckMenuSlot2();
        } else
    #endif
        {
            PollCardChange();
            WaitForCardId();
            if (PollCardChange() || (HadSlot2AtBoot() && WasSlot2Removed()))
                RequestPowerOff();
        }
        if (AfterSleepCallbackSlot)
            AfterSleepCallbackSlot();
        ResumeSoundPlayback();
        LidAndSleepState &= ~SLEEPING;
    } else if (
#ifdef EXTEND_HOTPLUG
        !MenuCardsActive &&
#endif
        (PollCardChange() || (HadSlot2AtBoot() && WasSlot2Removed()))) {
        SuspendSoundPlayback();
    #if (FW_REGION == INTL && FW_INTL_VERSION >= 2) || FW_REGION == IQUE || FW_REGION == KOR
        /* Card removal also runs the sleep preparation hook. / 移除卡带时也先执行休眠前回调。 */
        if (BeforeSleepCallbackSlot)
            BeforeSleepCallbackSlot();
    #endif
        HaltUntilReset();
    } else if ((LidAndSleepState & LID_OPENED) == LID_OPENED) {
#ifdef EXTEND_HOTPLUG
        if (MenuCardsActive) {
            RecheckMenuSlot1();
            RecheckMenuSlot2();
        }
#endif
        if (LidOpenedCallbackSlot)
            LidOpenedCallbackSlot();
    }
#ifdef EXTEND_HOTPLUG
    if (MenuCardsActive && (BOOT_FLAGS & BOOT_UI_REQUEST) && (BOOT_FLAGS & BOOT_ARM7_READY) &&
        BOOT_SHARED->arm7State == WAIT_REQUEST) {
        PollBackgroundSlot1();
        PollBackgroundSlot2();
    }
#endif
}

void SignalWakeAlarm(void)
{
    if ((LidAndSleepState & ALARM_ACTIVE) == ALARM_ACTIVE)
        LidAndSleepState |= ALARM_PENDING;
}

int SetWakeAlarm(const struct AlarmUi *source)
{
    if ((LidAndSleepState & ALARM_BLOCKED) != ALARM_BLOCKED) {
        LidAndSleepState |= ALARM_ACTIVE;
        WakeAlarm.hour = source->settings->hour;
        WakeAlarm.minute = source->settings->minute;
        WakeAlarm.enabled = 2 | 4; /* Hour and minute only. / 只匹配时、分。 */
        WakeAlarmEnabled = 1;
        SetRtcAlarmCallback(SignalWakeAlarm);
        SetRtcAlarmEnabled(0, &WakeAlarmEnabled);
        WriteRtcAlarm(0, &WakeAlarm);
        return 1;
    }
    return 0;
}

void AcknowledgeWakeAlarm(void)
{
    if ((LidAndSleepState & ALARM_ACTIVE) == ALARM_ACTIVE) {
        u32 mask = Arm9DisableIrqReturnPriorMask();
        LidAndSleepState &= ~ALARM_PENDING;
        Arm9RestoreIrqMask(mask);
    }
}

void ClearWakeAlarm(void)
{
    if ((LidAndSleepState & ALARM_ACTIVE) == ALARM_ACTIVE) {
        u32 mask = Arm9DisableIrqReturnPriorMask();
        LidAndSleepState &= ~ALARM_ACTIVE;
        LidAndSleepState &= ~ALARM_PENDING;
        Arm9RestoreIrqMask(mask);
    }
}

void SetBeforeSleepCallback(LidCallback callback)
{
    BeforeSleepCallbackSlot = callback;
}

void SetAfterSleepCallback(LidCallback callback)
{
    AfterSleepCallbackSlot = callback;
}

void SetLidOpenedCallback(LidCallback callback)
{
    LidOpenedCallbackSlot = callback;
}
