#include "radio_service.h"

void CopyConnectionSsid(const void *src, void *dst, u32 size);
void FillConnectionSequences(u16 value, void *dst, u32 size);
struct DriverReply *DriverCommand03(u16 *work, u16 timeout, const struct ScanHeader *header);
struct DriverReply *DriverCommand04(u16 *work, const u16 *address, u16 mode, u16 timeout);
static void ReportConnectError(u16 operation, u16 error);

void HandleRadioConnect(struct RadioPacket *packet)
{
    struct {
        u32 buffer[128];
        struct ScanHeader header;
    } join;
    u16 first[3], second[3];
    volatile u16 initial;
    struct ConnectRequest *request = (struct ConnectRequest *)packet;
    u16 *work = (u16 *)join.buffer;
    struct WirelessService *service = GetWirelessService();
    struct WirelessState *state = service->state;
    struct DriverReply *response;
    struct RadioReply *reply;

    CopyRadioPayload(service->dma, request->host, &state->host, sizeof(state->host));
    /* A full game header can explicitly close entry. / 完整的游戏信息头可以禁止加入。 */
    if (state->host.header.gameInfoSize >= sizeof(struct ScanGameInfo)
        && !(state->host.game.flags & 1)) {
        reply = BeginRadioReply();
        reply->command = 12;
        reply->result = 11;
        reply->values[0] = 6;
        SendRadioReply(reply);
        return;
    }
    if (!((1u << state->host.header.channel) & state->status->driverChannels)) {
        reply = BeginRadioReply();
        reply->command = 12;
        reply->result = 6;
        reply->values[0] = 6;
        SendRadioReply(reply);
        return;
    }
    reply = BeginRadioReply();
    reply->command = 12;
    reply->result = RADIO_SUCCESS;
    reply->values[0] = 6;
    SendRadioReply(reply);

    if (state->status->rateMode == 1) {
        if (state->host.header.basicRates & 1)
            state->status->rateMode = 1;
        else
            state->status->rateMode = 2;
    } else {
        if (state->host.header.basicRates & 2)
            state->status->rateMode = 2;
        else
            state->status->rateMode = 1;
    }
    if (state->host.header.capability & 0x20)
        state->status->shortPreamble = 1;
    else
        state->status->shortPreamble = 0;
    if (state->host.header.capability & 0x10)
        state->status->useOptions = 1;
    else
        state->status->useOptions = 0;
    if (!state->host.header.gameInfoSize)
        state->status->role = 3;
    else
        state->status->role = 2;
    if (!PrepareRadioDriver(12, work))
        return;
    response = DriverCommand303(work);
    if (response->result) {
        ReportConnectError(0x303, response->result);
        return;
    }

    CopyRadioPayload(service->dma, &state->host, &join.header, sizeof(join.header));
    if (state->status->role == 2) {
        /* The caller supplies only the last 24 SSID bytes. / 调用方只提供 SSID 后 24 字节。 */
        join.header.ssidLength = sizeof(join.header.ssid);
        join.header.ssid[0] = state->host.game.groupLow;
        join.header.ssid[1] = state->host.game.groupHigh;
        join.header.ssid[2] = state->host.game.session;
        join.header.ssid[3] = 0;
        CopyConnectionSsid(request->ssid, &join.header.ssid[4], sizeof(request->ssid));
    }
    response = DriverCommand03(work, 2000, &join.header);
    if (response->result || response->data[0]) {
        ReportConnectError(3, response->result);
        return;
    }
    SwapRadioAddress(state->status->parentAddress, &response->data[1]);
    state->status->sendSize = state->host.game.childSize + 2
                            + ((state->host.game.flags & 4) ? 6 : 0);
    state->status->receiveSize = state->host.game.parentSize + 4
                               + ((state->host.game.flags & 4) ? 42 : 0);

    /* Commands 4 and 6 map the same rejection to different results.
     * 驱动命令 4 和 6 对同一个拒绝状态上报不同结果。 */
    SwapRadioAddress(first, state->status->parentAddress);
    response = DriverCommand04(work, first, 0, 2000);
    if (response->result == 12 && response->data[0] == 19) {
        reply = BeginRadioReply();
        reply->command = 12;
        reply->result = 12;
        SendRadioReply(reply);
        return;
    }
    if (response->result || response->data[0]) {
        ReportConnectError(4, response->result);
        return;
    }
    SwapRadioAddress(second, state->status->parentAddress);
    response = AssociateWithStation(work, second, 1, 2000);
    if (response->result == 12 && response->data[0] == 19) {
        reply = BeginRadioReply();
        reply->command = 12;
        reply->result = 11;
        SendRadioReply(reply);
        return;
    }
    if (response->result || response->data[0]) {
        ReportConnectError(6, response->result);
        return;
    }
    state->status->playerId = response->data[1];
    state->status->session = state->host.game.session;
    initial = 1;
    FillConnectionSequences(initial, state->status->sequences, 32);
    InitSendQueue();

#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    {
        u8 sample = DecodeRadioSignal(state->host.header.signal);
        state->status->signal = ClassifyRadioSignal(sample);
        InitRadioSignalHistory(sample);
    }
#endif
    state->status->state = RADIO_CHILD;
    reply = BeginRadioReply();
    reply->command = 12;
    reply->result = RADIO_SUCCESS;
    reply->values[0] = 7;
    reply->values[1] = state->status->playerId;
    SendRadioReply(reply);
}

static void ReportConnectError(u16 operation, u16 error)
{
    struct RadioReply *reply = BeginRadioReply();
    reply->command = 12;
    reply->result = RADIO_FAILURE;
    reply->operation = operation;
    reply->error = error;
    SendRadioReply(reply);
}

static void ReportEndScanError(u16 operation, u16 error);

void HandleRadioEndScan(struct RadioPacket *packet)
{
    u32 buffer[128];
    u16 *work = (u16 *)buffer;
    struct WirelessState *state = GetWirelessService()->state;
    struct RadioReply *reply;
    struct DriverReply *response;

    if (state->status->state != 5) {
        reply = BeginRadioReply();
        reply->command = 11;
        reply->result = 3;
        SendRadioReply(reply);
        return;
    }
    response = DriverCommand302(work);
    if (response->result) {
        ReportEndScanError(0x302, response->result);
        return;
    }
    state->status->state = 2;
    reply = BeginRadioReply();
    reply->command = 11;
    reply->result = RADIO_SUCCESS;
    SendRadioReply(reply);
}

static void ReportEndScanError(u16 operation, u16 error)
{
    struct RadioReply *reply = BeginRadioReply();
    reply->command = 11;
    reply->result = RADIO_FAILURE;
    reply->operation = operation;
    reply->error = error;
    SendRadioReply(reply);
}
