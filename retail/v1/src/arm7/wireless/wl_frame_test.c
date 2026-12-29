#include "wl_service_calls.h"
#include "wl_alarm.h"
#include "wl_registers.h"

struct WlTestFrame {
    u16 status, field02, retries, field06, rate, length;
    u16 payload[764];
};

#define WL_TX_RAM ((volatile struct WlTestFrame *)0x04804000)
#define WL_IE WL_REGISTER(0x012)
#define WL_IF WL_REGISTER(0x010)
#define WL_POWER_FORCE WL_REGISTER(0x040)
#define WL_TX_LOCATION WL_REGISTER(0x0a0)
#define WL_TX_RESET WL_REGISTER(0x0ac)
#define WL_TX_REQUEST WL_REGISTER(0x0ae)
#define WL_TX_HEADER WL_REGISTER(0x194)

void StartWlActivity(void);
void StopWlActivity(void);
void FillWlTestHeader(u16 value, volatile void *dst, u32 size);
int SetWlChannel(unsigned channel, int change);

void StartWlFrameTest(struct DriverMessage *request)
{
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    #define activeLink (&WL_DEVICE->link)
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    struct WlLink *activeLink = &WL_DEVICE->link;
#endif
    volatile u16 zero;
    volatile struct WlTestFrame *frame = WL_TX_RAM;
    u32 i;
    volatile u16 *p;

    StartWlActivity();
    StopWlActivity();
    activeLink->savedBaseband6 = ReadWlBaseband(6);
    if (request->data[1] == 4)
        WriteWlBaseband(6, 0);
    zero = 0;
    FillWlTestHeader(zero, frame, 12);
    frame->rate = 20;
    frame->length = 2000;
    p = frame->payload;
    for (i = 0; i < 0x5f8; i += 2)
        *p++ = 0x5555;
    frame->payload[0] = 8;
    WL_TX_HEADER = 6;
    activeLink->state = WL_TEST_FRAMES;
    activeLink->repeatTest = 1;

#if FW_REGION == INTL && FW_INTL_VERSION < 3
    WL_POWER_FORCE = 0x8000;
    SetWlChannel(request->data[3], 1);
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    SetWlChannel(request->data[3], 1);
    WL_POWER_FORCE = 0x8000;
    WaitWlUs(1500);
#endif

    WL_IE = 2;
    WL_MODE_RESET = 1;
    WL_TX_REQUEST = 1;
    WL_TX_LOCATION = 0x8000 | (u16)(((u32)frame & 0x3fff) >> 1);
}

void ContinueWlFrameTest(void)
{
    /* TX completion handles the last reset after a stop request.
     * 收到停止请求后，由发送完成中断执行最后的复位。 */
    if (WL_DEVICE->link.repeatTest) {
        volatile struct WlTestFrame *frame = WL_TX_RAM;
        frame->status = 0;
        frame->retries = 0;
        WL_TX_LOCATION |= 0x8000;
    } else {
        WL_TX_RESET = 1;
        WL_MODE_RESET = 0;
        WL_IE = 2;
        WL_IF = 0xffff;
        WL_TX_HEADER = 0;
        WL_POWER_FORCE = 0;
    }
}
