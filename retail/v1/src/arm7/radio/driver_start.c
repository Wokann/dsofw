#include "radio_driver.h"

int DivideGameInfoSize(int bytes, int divisor);
void CopyParentSsid(const void *src, void *dst, u32 bytes);
void CopyParentGameInfo(const void *src, void *dst, u32 bytes);

struct DriverReply *StartDriverNetwork(u16 *work, u16 length, const u16 *ssid, u16 period,
                                      u16 dtimPeriod, u16 channel, u16 basic, u16 supported,
                                      u16 size, void *info)
{
    struct DriverStartRequest *start = (struct DriverStartRequest *)work;

    InitRequest(&start->message, 9);
    /* Round the game info byte count up to halfwords after the fixed 23 halfwords.
     * 固定字段共 23 个半字，附加游戏信息的字节数向上取整到半字。 */
    start->message.words = 23 + DivideGameInfoSize(size + 1, 2);
    start->ssidLength = length;
    /* The SSID field is always copied in full. / SSID 固定复制整个 32 字节字段。 */
    CopyParentSsid(ssid, start->ssid, sizeof(start->ssid));
    start->beaconInterval = period;
    start->dtimPeriod = dtimPeriod;
    start->channel = channel;
    start->basicRates = basic;
    start->supportedRates = supported;
    start->gameInfoSize = size;
    CopyParentGameInfo(info, start->gameInfo, size);
    return ExchangeRequest(&start->message, 1);
}
