#include "wl_alarm.h"
#include "wl_registers.h"

#define WL_POWER_FORCE WL_REGISTER(0x040)
#define WL_TEST_CONTROL WL_REGISTER(0x1a0)
#define WL_TEST_PATTERN WL_REGISTER(0x1a2)
#define WL_TEST_RATE WL_REGISTER(0x1a4)

int SetWlChannel(unsigned channel, int change);
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    void CopyWlConfig(unsigned offset, unsigned size, u8 *dst);
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    void ReadWlFlashRange(unsigned offset, unsigned size, u8 *dst);
#endif
int CheckWlConfig(u32 *report);
void StartWlFrameTest(struct DriverMessage *request);

int WlRadioTest(struct DriverMessage *request, struct DriverReply *reply)
{
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    #define activeLink (&WL_DEVICE->link)
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    struct WlLink *activeLink = &WL_DEVICE->link;
#endif
    u32 value;

    reply->words = 1;
    if ((activeLink->state & 0xf0) != WL_IDLE)
        return 1;
    if (request->data[0] > 1)
        return 5;
    if (request->data[2] != 10 && request->data[2] != 20)
        return 5;
    if (!WlChannelEnabled(request->data[3]))
        return 5;
    if (request->data[1] > 4)
        return 5;
    if (CheckWlConfig(0))
        return 14;
    switch (request->data[0]) {
    case 1:
        if (activeLink->state != WL_IDLE)
            return 1;

    #if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
        value = 0;
        ReadWlFlashRange(BASEBAND_OFFSET + 1, 1, (u8 *)&value);
        if (value != ReadWlBaseband(1)) {
            WriteWlBaseband(1, value);
            WaitWlUs(5000);
        }
    #endif

        switch (request->data[1]) {
        case 0:
        case 1:
        case 2:
            activeLink->state = WL_TEST_SIGNAL;

        #if FW_REGION == INTL && FW_INTL_VERSION < 3
            WL_POWER_FORCE = 0x8000;
            SetWlChannel(request->data[3], 1);
            activeLink->testRate = (u16)(request->data[2] >> 4);
        #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
            SetWlChannel(request->data[3], 1);
            WL_POWER_FORCE = 0x8000;
            WaitWlUs(1500);
            activeLink->testRate = request->data[2];
        #endif

            value = ReadWlBaseband(2);
            if (request->data[1] <= 1)
                value |= 0x10;
            WL_TEST_RATE = request->data[2];
            if (request->data[1] == 1) {
                value |= 0x20;
                WL_TEST_PATTERN = 3;
            } else {
                WL_TEST_PATTERN = request->data[1];
            }
            WriteWlBaseband(2, value);
            WL_TEST_CONTROL = 0x823;
            break;
        case 3:
        case 4:
            StartWlFrameTest(request);
            break;
        }
        break;
    case 0:
        if (activeLink->state == WL_TEST_SIGNAL) {
            StopWlMaintenance();
            WL_TEST_CONTROL = 0;
            WL_TEST_PATTERN = 1;
            WL_POWER_FORCE = 0;
            value = ReadWlBaseband(2);
            value &= ~0x30;
            WriteWlBaseband(2, value);
        } else if (activeLink->state == WL_TEST_FRAMES) {
            activeLink->repeatTest = 0;
            while (WL_MODE_RESET) {}
            WriteWlBaseband(6, activeLink->savedBaseband6);
        } else {
            return 1;
        }
        activeLink->state = WL_IDLE;
        break;
    }
    return 0;
}
