#include "wl_elements.h"
#include "wl_options.h"

extern const u16 WlBroadcastAddress[3];
void RunWlMeasure(void);
u8 ReadWlByte(const u8 *address);
int SetWlBeaconInterval(u16 interval);
int SetWlDtimPeriod(u16 period);
int SetWlChannel(unsigned channel, int change);
int SetWlRates(const u16 *rates);
int InitWlGameInfo(u16 size, const u16 *info);
void StartWlActivity(void);

/* V1/V2 reload the device pointer on each access.
 * V1/V2 每次访问都重新取设备指针。 */
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    #define measureWork (&WL_DEVICE->management.measure)
    #define activeLink (&WL_DEVICE->link)
    #define config (&WL_DEVICE->settings)
#endif

int WlStartNetwork(struct DriverMessage *request, struct DriverReply *reply)
{
#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    struct WlLink *activeLink = &WL_DEVICE->link;
    struct WlSettings *config = &WL_DEVICE->settings;
#endif
    struct DriverStartRequest *start = (struct DriverStartRequest *)request;

    reply->words = 1;
    if (config->configuredMode != 1 && config->configuredMode != 0)
        return 11;
    if (activeLink->state != WL_READY)
        return 1;
    if (start->ssidLength > 32)
        return 5;
    if (!start->ssidLength)
        return 5;
    if (start->beaconInterval < 10)
        return 5;
    if (start->beaconInterval > 1000)
        return 5;
    if (!start->dtimPeriod)
        return 5;
    if (start->dtimPeriod > 255)
        return 5;
    if (start->channel & 0xfff0)
        return 5;
    if (!WlChannelEnabled(start->channel))
        return 5;
    if (!start->basicRates)
        return 5;
    if (start->basicRates & ~0xfff)
        return 5;
    if (!start->supportedRates)
        return 5;
    if (start->supportedRates & ~0xfff)
        return 5;
    if (start->gameInfoSize > 128)
        return 5;
    if (CheckWlConfig(0))
        return 14;
    if (config->configuredMode == 0)
        SetWlBssid(WlBroadcastAddress);
    else
        SetWlBssid(config->address);
    SetWlSsid(start->ssidLength, start->ssid);
    SetWlBeaconInterval(start->beaconInterval);
    SetWlDtimPeriod(start->dtimPeriod);
    SetWlChannel(start->channel, 0);
    SetWlRates(&start->basicRates);
    InitWlGameInfo(start->gameInfoSize, start->gameInfo);
    activeLink->gameInfoChanged = 0;
    StartWlActivity();
    return 0;
}

int WlBeginMeasure(struct DriverMessage *request, struct DriverReply *reply)
{
#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    struct WlMeasureWork *measureWork = &WL_DEVICE->management.measure;
#endif
    struct DriverMeasureRequest *measure = (struct DriverMeasureRequest *)request;
    unsigned i;

    reply->words = 18;
    if (WL_DEVICE->link.state != WL_READY)
        return 1;
    if (measure->mode > 3)
        return 5;
    if (measure->threshold > 63)
        return 5;
    if (!measure->duration)
        return 5;
    if (measure->duration > 1000)
        return 5;
    for (i = 0; i < 16; i++) {
        unsigned channel = ReadWlByte(&((struct DriverMeasureRequest *)request)->channels[i]);
        if (!channel)
            break;
    #if FW_REGION == INTL && FW_INTL_VERSION < 3
        if (channel & 0xf0)
            return 5;
    #endif
        if (!WlChannelEnabled(channel))
            return 5;
    }
    if (!i)
        return 5;
    measureWork->request = measure;
    measureWork->reply = (struct DriverMeasureReply *)reply;

#if FW_REGION == INTL && FW_INTL_VERSION < 3
    reply->result = 0x80;
    measureWork->state = WL_MEASURE_START;
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    measureWork->state = WL_MEASURE_START;
    reply->result = 0x80;
#endif

    RunWlMeasure();
    return 0x80;
}
