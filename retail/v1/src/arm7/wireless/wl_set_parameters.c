#include "wl_options.h"

int SetWlLifetime(u16 value);
int SetWlBeaconLossLimit(unsigned limit);
int SetWlPostBeacon(u16 value, int joining);
int SetWlSsidMask(const u16 *mask);
int SetWlShortPreamble(u16 enabled);
int SetWlAuthenticationMode(unsigned mode);

int WlSetParameters(struct DriverMessage *request, struct DriverReply *reply)
{
    const struct DriverSettings *p = (const struct DriverSettings *)request;
    int result;

    reply->words = 1;
    if (WL_DEVICE->link.state != WL_IDLE)
        return 1;
    /* Apply every field and combine all error codes.
     * 所有字段依次设置，错误码按位合并。 */
    result = SetWlMacAddress(p->address);
    result |= SetWlRetryLimit(p->retryLimit);
    result |= SetWlEnabledChannels(p->enabledChannels);
    result |= SetWlMode(p->mode);
    result |= SetWlRateMode(p->rateMode);
    result |= SetWlPrivacyMode(p->privacyMode);
    result |= SetWlKeyIndex(p->keyIndex);
    result |= LoadWlKeys(p->keys);
    result |= SetWlOmitBeaconSsid(p->omitBeaconSsid);
    result |= SetWlRequireProbeSsid(p->requireProbeSsid);
    result |= SetWlBeaconLossLimit(p->beaconLossLimit);
    result |= SetWlPostBeacon(p->postBeacon, 0);
    result |= SetWlSsidMask(p->ssidMask);
    result |= SetWlShortPreamble(p->shortPreamble);
    result |= SetWlAuthenticationMode(p->authenticationMode);
    return result;
}

int WlSetMode(struct DriverMessage *request, struct DriverReply *reply)
{
    reply->words = 1;
    if ((unsigned)WL_DEVICE->link.state > WL_READY)
        return 1;
    if (WL_DEVICE->link.state == WL_READY && WL_DEVICE->link.busy)
        return 1;
    return SetWlMode(request->data[0]);
}

int WlSetPeerLifetime(struct DriverMessage *request, struct DriverReply *reply)
{
    struct WlPeer *peers = WL_DEVICE->settings.peers;
    unsigned i;

    reply->words = 1;
    if (request->data[0] >= WL_DEVICE->settings.peerLimit && request->data[0] != 0xffff)
        return 5;
    if (request->data[2] > 63 && request->data[2] != 0xffff)
        return 5;
    if (request->data[0] == 0xffff) {
        for (i = 1; i < WL_DEVICE->settings.peerLimit; i++) {
            peers[i].lifetimeLimit = request->data[1];
            if (peers[i].lifetime)
                peers[i].lifetime = request->data[1];
        }
    } else if (request->data[0]) {
        peers[request->data[0]].lifetimeLimit = request->data[1];
        if (peers[request->data[0]].lifetime)
            peers[request->data[0]].lifetime = request->data[1];
    }
    if (request->data[2])
        SetWlLifetime(request->data[2]);
    return 0;
}

int WlSetPeerLimit(struct DriverMessage *request, struct DriverReply *reply)
{
    reply->words = 1;
    if ((unsigned)WL_DEVICE->link.state > WL_READY)
        return 1;
    /* Include the local slot. / 计入本机使用的槽位。 */
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    request->data[0]++;
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    request->data[0] = request->data[0] + 1;
#endif
    if (request->data[0] > WL_DEVICE->settings.peerCapacity)
        return 5;
    WL_DEVICE->settings.peerLimit = request->data[0];
    return 0;
}

int WlSetBeaconReporting(struct DriverMessage *request, struct DriverReply *reply)
{
    int result = 1;

    reply->words = 1;
    if ((unsigned)WL_DEVICE->link.state >= WL_IDLE)
        result = SetWlBeaconReporting(request->data[0]);
    return result;
}
