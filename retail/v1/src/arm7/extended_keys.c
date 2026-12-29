#include "arm7_alarm.h"

#include "arm7_keys.h"

#define SHARED_KEYS (*(volatile u16 *)0x027fffa8)

enum { LID_CLOSED = 0x80, SHARED_LID_CLOSED = 0x8000,
       EXTENDED_KEYS = 0xb, KEY_INTERVAL = 0x82e };

static struct TimerAlarm KeyAlarm;
static int KeysStarted;

void PublishExtendedKeyState(void *arg);

int StartExtendedKeys(void)
{
    if (!Arm7TickReady() || !Arm7AlarmsReady())
        return 0;
    if (KeysStarted)
        return 0;
    Arm7CreateAlarm(&KeyAlarm);
    Arm7SetPeriodicAlarm(&KeyAlarm, Arm7GetTick() + KEY_INTERVAL, KEY_INTERVAL,
                          PublishExtendedKeyState, 0);
    KeysStarted = 1;
    return 1;
}

void PublishExtendedKeyState(void *arg)
{
    u16 hinge = 0;
    u16 keys;

    Arm7SetRcntMode(RCNT_GPIO);
    keys = KEY_XY;
    if (keys & LID_CLOSED)
        hinge = SHARED_LID_CLOSED;
    /* X, Y and debug use bits 10, 11 and 13. The lid moves to bit 15.
     * X、Y 和调试键对应第 10、11、13 位，合盖状态单独放在第 15 位。 */
    SHARED_KEYS = ((keys & EXTENDED_KEYS) << 10) | hinge;
}
