#include "rtc_device.h"

void SelectRtc(void);
void SendRtcCommandByte(u32 direction, u32 reg);
void ReceiveRtcBytes(volatile void *data, u32 length);
void SendRtcBytes(const volatile void *data, u32 length);
void DeselectRtc(void);

void TransferRtc(u32 direction, u32 reg, volatile void *data, u32 length)
{
    SelectRtc();
    /* Direction and register share one command byte. / 方向和寄存器合用一个命令字节。 */
    SendRtcCommandByte(direction, reg);
    switch (direction) {
    case RTC_READ:
        ReceiveRtcBytes(data, length);
        break;
    case RTC_WRITE:
        SendRtcBytes(data, length);
        break;
    }
    DeselectRtc();
}
