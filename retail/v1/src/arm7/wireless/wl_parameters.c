#include "wl_elements.h"

int WlGameInfoDivide(int value, int divisor);
int SetWlGameInfo(unsigned length, const u16 *data);

int WlSetGameInfo(struct DriverMessage *request, struct DriverReply *reply)
{
    unsigned length;

    reply->words = 1;
    if (WL_DEVICE->settings.configuredMode != 1)
        return 11;
    length = request->data[0];
    if (request->words < WlGameInfoDivide(length + 1, 2) + 1)
        return 4;
    return SetWlGameInfo(length, &request->data[1]);
}

int WlReadAddress(struct DriverMessage *request, struct DriverReply *reply)
{
    reply->words = 4;
    CopyWlAddress(reply->data, WL_DEVICE->settings.address);
    return 0;
}

int WlReadChannels(struct DriverMessage *request, struct DriverReply *reply)
{
    reply->words = 3;
    reply->data[0] = WL_DEVICE->settings.enabledChannels;
    reply->data[1] = WL_DEVICE->link.channel;
    return 0;
}

int WlReadConfiguredMode(struct DriverMessage *request, struct DriverReply *reply)
{
    reply->words = 2;
    reply->data[0] = WL_DEVICE->settings.configuredMode;
    return 0;
}

int WlReadPrivacyMode(struct DriverMessage *request, struct DriverReply *reply)
{
    reply->words = 2;
    reply->data[0] = WL_DEVICE->settings.privacyMode;
    return 0;
}
