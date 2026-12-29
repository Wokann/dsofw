#include "wl_service_calls.h"
#include "wl_task_call.h"
#include "wl_elements.h"
#include "wl_options.h"

void RunWlAuthentication(void);
void RunWlAssociation(void);
void CancelWlTxByAddress(const u16 *address);
int SetWlShortPreamble(u16 enabled);
int SetWlBeaconInterval(u16 interval);
int SetWlChannel(unsigned channel, int change);
int SetWlRates(const u16 *rates);
u8 ReadWlByte(const u8 *address);
int SetWlPowerSave(unsigned enabled);
int SetWlPowerForce(u16 value);
int SetWlPowerState(unsigned state);
void StopWlActivity(void);
void ClearWlCounters(void);

struct DriverJoinRequest {
    struct DriverMessage message;
    u16 timeout, reserved;
    struct ScanHeader network;
};

int WlResetManagement(struct DriverMessage *request, struct DriverReply *reply)
{
    reply->words = 1;
    if (request->data[0] > 1)
        return 5;
    StopWlActivity();
    if (request->data[0] == 1)
        ClearWlCounters();
    return 0;
}

int WlConfigurePowerSave(struct DriverMessage *request, struct DriverReply *reply)
{
    reply->words = 9;
    if (request->data[0] > 1)
        return 5;
    if (request->data[1] > 1)
        return 5;
    if (request->data[2] > 1)
        return 5;
    SetWlPowerSave(request->data[0]);
    if (request->data[0] == 1) {
        if (request->data[1] == 1)
            SetWlPowerForce(0x8001);
        else
            SetWlPowerForce(0);
        WL_DEVICE->link.powerOption = request->data[2];
    } else {
        SetWlPowerForce(0x8000);
        SetWlPowerState(2);
    }
    return 0;
}

/* V1/V2 reload the device pointer on each access.
 * V1/V2 每次访问都重新取设备指针。 */
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    #define wlDevice (WL_DEVICE)
    #define activeLink (&wlDevice->link)
    #define mlmeWork (&wlDevice->management.mlme)
    #define scanWork (&wlDevice->management.scan)
#endif

int WlBeginScan(struct DriverMessage *request, struct DriverReply *reply)
{
#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    struct WlDevice *wlDevice = WL_DEVICE;
    struct WlScanWork *scanWork = &wlDevice->management.scan;
#endif
    struct DriverScanRequest *scan = (struct DriverScanRequest *)request;
    unsigned i;

    scanWork->remainingWords = reply->words - 2;
    reply->words = 3;
    if (wlDevice->settings.configuredMode != 1 && wlDevice->settings.configuredMode != 3 && wlDevice->settings.configuredMode != 2)
        return 11;
    if (WL_DEVICE->link.state < (unsigned)WL_READY)
        return 1;
    if (scan->params.ssidLength > 32)
        return 5;
    if (scan->params.passive > 1)
        return 5;
    if (!ReadWlByte(scan->params.channels))
        return 5;
    if (scan->params.period > 1000)
        return 5;
    if (scan->params.period < 10)
        return 5;
    if (scan->params.knownCount > 16)
        return 5;
    for (i = 0; i < 16; i++) {
        unsigned channel = ReadWlByte(&((struct DriverScanRequest *)request)->params.channels[i]);
        if (!channel)
            break;
    #if FW_REGION == INTL && FW_INTL_VERSION < 3
        if (channel & 0xf0)
            return 5;
    #endif
        if (!WlChannelEnabled(channel))
            return 5;
    }
    SetWlBssid(scan->params.bssid);
    SetWlSsid(scan->params.ssidLength, scan->params.ssid);
    scanWork->request = scan;
    scanWork->reply = (struct DriverScanReply *)reply;
    scanWork->state = WL_SCAN_START;
    ScheduleWlTask(2, 0);
    return 0x80;
}

int WlBeginJoin(struct DriverMessage *request, struct DriverReply *reply)
{
#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    struct WlDevice *wlDevice = WL_DEVICE;
    struct WlLink *activeLink = &wlDevice->link;
    struct WlMlmeWork *mlmeWork = &wlDevice->management.mlme;
#endif
    struct DriverJoinRequest *join = (struct DriverJoinRequest *)request;

    reply->words = 5;
    if (wlDevice->settings.configuredMode != 3 && wlDevice->settings.configuredMode != 2)
        return 11;
    if (activeLink->state < (unsigned)WL_READY)
        return 1;
    ChangeWlState(WL_READY);
    if (join->network.bssid[0] & 1)
        return 5;
    if (!join->network.ssidLength)
        return 5;
    if (join->network.ssidLength > 32)
        return 5;
    if (join->network.beaconInterval < 10)
        return 5;
    if (join->network.beaconInterval > 1000)
        return 5;
    if (join->network.dtimPeriod > 255)
        return 5;
    if (join->network.channel & 0xfff0)
        return 5;
    if (!WlChannelEnabled(join->network.channel))
        return 5;
    if (join->network.basicRates & ~0xfff)
        return 5;
    if (join->network.supportedRates & ~0xfff)
        return 5;
    if (!join->network.basicRates)
        return 5;
    if (!(join->network.supportedRates | join->network.basicRates))
        return 5;
    if (join->timeout > 2000)
        return 5;
    if (CheckWlConfig(0))
        return 14;
    if (!(join->network.capability & 0x20))
        SetWlShortPreamble(0);
    SetWlBssid(join->network.bssid);
    SetWlSsid(join->network.ssidLength, join->network.ssid);
    SetWlBeaconInterval(join->network.beaconInterval);
    SetWlChannel(join->network.channel, 0);
    SetWlRates(&join->network.basicRates);
    mlmeWork->request = request;
    mlmeWork->reply = reply;
    mlmeWork->state = 0x20;
    ScheduleWlTask(2, 1);
    return 0x80;
}

int WlBeginAuthentication(struct DriverMessage *request, struct DriverReply *reply)
{
#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    struct WlDevice *wlDevice = WL_DEVICE;
    struct WlLink *activeLink = &wlDevice->link;
    struct WlMlmeWork *mlmeWork = &wlDevice->management.mlme;
#endif
    reply->words = 6;
    if (wlDevice->settings.configuredMode != 3 && wlDevice->settings.configuredMode != 2)
        return 11;
    if (activeLink->state < (unsigned)WL_READY)
        return 1;
    if (request->data[0] & 1)
        return 5;
    if (request->data[3] > 1)
        return 5;
    if (request->data[4] > 2000)
        return 5;
    if (request->data[4] < 10)
        return 5;
    ChangeWlState(WL_READY);
    mlmeWork->request = request;
    mlmeWork->reply = reply;
    mlmeWork->state = WL_AUTH_START;
    reply->data[4] = mlmeWork->request->data[3];
    CopyWlAddress(&reply->data[1], mlmeWork->request->data);
    RunWlAuthentication();
    return 0x80;
}

int WlBeginDisconnect(struct DriverMessage *request, struct DriverReply *reply)
{
    struct WlTxFrame *frame;

    reply->words = 4;
    if (WL_DEVICE->settings.configuredMode != 3 && WL_DEVICE->settings.configuredMode != 2 && WL_DEVICE->settings.configuredMode != 1)
        return 11;
    if (WL_DEVICE->link.state < (unsigned)WL_AUTHENTICATED)
        return 1;
    if ((WL_DEVICE->settings.configuredMode == 3 || WL_DEVICE->settings.configuredMode == 2) && (request->data[0] & 1))
        return 5;
    CopyWlAddress(reply->data, request->data);
    frame = BuildWlDeauthentication(reply->data, request->data[3]);
    if (!frame)
        return 8;

#if FW_REGION == INTL && FW_INTL_VERSION < 3
    CancelWlTxByAddress(request->data);
    WL_DEVICE->management.mlme.request = request;
    WL_DEVICE->management.mlme.reply = reply;
    WL_DEVICE->management.mlme.state = 0x41;
    QueueWlManagementFrame(frame);
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    WL_DEVICE->management.mlme.request = request;
    WL_DEVICE->management.mlme.reply = reply;
    WL_DEVICE->management.mlme.state = 0x41;
    if (request->data[0] & 1) {
        QueueWlGroupFrame(&WL_DEVICE->buffers.events, (struct DriverMessage *)frame - 1);
        if (!(WL_DEVICE->powerSavePeers & ~WL_DEVICE->inactivePeers))
            StartWlGroupTx();
    } else {
        CancelWlTxByAddress(request->data);
        QueueWlManagementFrame(frame);
    }
#endif

    return 0x80;
}

int WlBeginAssociation(struct DriverMessage *request, struct DriverReply *reply)
{
#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    struct WlDevice *wlDevice = WL_DEVICE;
    struct WlLink *activeLink = &wlDevice->link;
    struct WlMlmeWork *mlmeWork = &wlDevice->management.mlme;
#endif
    reply->words = 3;
    if (wlDevice->settings.configuredMode != 3 && wlDevice->settings.configuredMode != 2)
        return 11;
    if (activeLink->state < (unsigned)WL_AUTHENTICATED)
        return 1;
    if (request->data[0] & 1)
        return 5;
    if (!request->data[3])
        return 5;
    if (request->data[3] > 255)
        return 5;
    if (request->data[4] > 2000)
        return 5;
    if (request->data[4] < 10)
        return 5;
    ChangeWlState(WL_AUTHENTICATED);
    ClearWlAssociationId();
    activeLink->listenInterval = request->data[3];
    activeLink->listenIntervalCopy = request->data[3];
    mlmeWork->request = request;
    mlmeWork->reply = reply;
    mlmeWork->state = 0x50;
    RunWlAssociation();
    return 0x80;
}
