#include "radio_driver.h"

void CopyScanBssid(const void *src, void *dst, u32 size);
void CopyScanSsid(const void *src, void *dst, u32 size);
void CopyScanChannels(const void *src, void *dst, u32 size);

struct DriverScanReply *DriverCommand02(u16 *work, u16 bytes, u16 *bssid, u16 length,
                                       u16 *ssid, u16 passive, u8 *channels, u16 period)
{
    struct DriverMessage *request = (struct DriverMessage *)work;
    struct DriverScanRequest *scan = (struct DriverScanRequest *)work;

    InitRequest(request, 2);
    request->words = sizeof(scan->params) / sizeof(u16);
    CopyScanBssid(bssid, scan->params.bssid, sizeof(scan->params.bssid));
    scan->params.ssidLength = length;
    CopyScanSsid(ssid, scan->params.ssid, sizeof(scan->params.ssid));
    scan->params.passive = passive;
    CopyScanChannels(channels, scan->params.channels, sizeof(scan->params.channels));
    scan->params.period = period;
    scan->params.knownCount = 0;
    return (struct DriverScanReply *)ExchangeRequest(request, ((u32)bytes >> 1) - 44);
}
