#include "radio_service.h"

struct DriverScanReply *DriverCommand02(u16 *work, u16 bytes, u16 *bssid, u16 length,
                                       u16 *ssid, u16 passive, u8 *channels, u16 period);
void FillScanSsid(u16 value, void *dst, u32 size);
void ClearScanChannels(void *dst, int value, u32 size);
void ClearScanResult(u32 dma, void *dst, u32 value, u32 size);
u8 DecodeRadioSignal(u8 sample);
static void ReportScanError(u16 operation, u16 error);

void HandleRadioScan(struct RadioPacket *packet)
{
    u32 buffer[128];
    u16 *work = (u16 *)buffer;
    u16 ssid[16];
    u8 channels[16];
    u16 bssid[3];
    volatile u16 wildcard;
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    u8 sample;
#endif
    struct ScanRequest *request = (struct ScanRequest *)packet;
    struct WirelessService *service = GetWirelessService();
    struct WirelessState *state = service->state;
    struct DriverReply *response;
    struct DriverScanReply *scan;
    struct ScanResponse *reply;
    u16 channel, period;

    state->status->scanResult = request->result;
    channel = request->channel;
    state->status->scanChannel = channel;
    period = request->period;
    bssid[0] = request->bssid[0];
    bssid[1] = request->bssid[1];
    bssid[2] = request->bssid[2];
    /* A zero channel reports an error but still reaches the mask test.
     * 信道 0 上报错误后仍会继续检查位图。 */
    if (channel == 0) {
        reply = BeginRadioReply();
        reply->command = 10;
        reply->result = 6;
        SendRadioReply(reply);
    }
    if (!((1u << channel) & state->status->driverChannels)) {
        reply = BeginRadioReply();
        reply->command = 10;
        reply->result = 6;
        SendRadioReply(reply);
        return;
    }

    state->status->role = 2;
    response = DriverCommand308(work);
    if (response->result) {
        ReportScanError(0x308, response->result);
        return;
    }
    if (response->data[0] == 16) {
        if (!PrepareRadioDriver(10, work))
            return;
        response = DriverCommand303(work);
        if (response->result) {
            ReportScanError(0x303, response->result);
            return;
        }
        state->status->state = 3;
        response = DriverCommand01(work, 1, 0, 1);
        if (response->result) {
            ReportScanError(1, response->result);
            return;
        }
    }
    state->status->state = 5;
    wildcard = 0xffff;
    FillScanSsid(wildcard, ssid, sizeof(ssid));
    channels[0] = channel;
    ClearScanChannels(&channels[1], 0, sizeof(channels) - 1);
    scan = DriverCommand02(work, 0x11c, bssid, 0, ssid, 1, channels, period);
    if (scan->result) {
        ReportScanError(2, scan->result);
        return;
    }

    reply = BeginRadioReply();
    if (!scan->count) {
        reply->command = 10;
        reply->result = RADIO_SUCCESS;
        reply->state = 4;
        reply->channel = channel;
        reply->signal = 0;
    } else {
        /* ARM9 receives both the full descriptor and a shorter callback record.
         * ARM9 接收完整扫描描述及单独的回调记录。 */
        ClearScanResult(service->dma, state->status->scanResult + 0x40, 0, 128);
    #if FW_REGION == INTL && FW_INTL_VERSION == 1
        CopyRadioPayload(service->dma, &scan->header, state->status->scanResult, 0xc0);
    #elif (FW_REGION == INTL && FW_INTL_VERSION >= 2) || FW_REGION == IQUE || FW_REGION == KOR
        CopyRadioPayload(service->dma, &scan->header, state->status->scanResult, scan->header.length * 2);
    #endif
        reply->command = 10;
        reply->result = RADIO_SUCCESS;
        reply->state = 5;
        reply->channel = scan->header.channel;
    #if FW_REGION == INTL && FW_INTL_VERSION < 3
        sample = DecodeRadioSignal(scan->header.signal);
        reply->signal = RadioSignalLevel(&sample, 1);
    #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
        reply->signal = ClassifyRadioSignal(DecodeRadioSignal(scan->header.signal));
    #endif
        reply->ssidLength = scan->header.ssidLength;
        SwapRadioAddress(reply->bssid, scan->header.bssid);
        CopyRadioPayload(service->dma, scan->header.ssid, reply->ssid, sizeof(reply->ssid));
        reply->length = scan->header.gameInfoSize;
        if (reply->length > sizeof(reply->gameInfo)) {
            reply->command = 10;
            reply->result = RADIO_SUCCESS;
            reply->state = 4;
            reply->channel = channel;
            reply->signal = 0;
        } else {
            ClearScanResult(service->dma, &reply->gameInfo, 0, sizeof(reply->gameInfo));
            CopyRadioPayload(service->dma, scan->gameInfo, &reply->gameInfo,
                             (reply->length + 1) & ~1);
        }
    }
    SendRadioReply(reply);
}

static void ReportScanError(u16 operation, u16 error)
{
    struct RadioReply *reply = BeginRadioReply();
    reply->command = 10;
    reply->result = RADIO_FAILURE;
    reply->operation = operation;
    reply->error = error;
    SendRadioReply(reply);
}

static void ReportEndParentError(u16 operation, u16 error);

void HandleRadioEndParent(struct RadioPacket *packet)
{
    u16 work[256], address[4];
    struct WirelessState *state = GetWirelessService()->state;
    struct DriverReply *response;
    struct RadioReply *reply;
    int i;

    for (i = 1; i < 16; i++) {
        if (state->status->connectedMask & (1 << i)) {
            SwapRadioAddress(address, state->status->childAddresses[i - 1]);
            /* Clear both masks even if the peer is gone. / 断开失败时也要清除两个掩码。 */
            DisconnectStation(work, address, 3);

        #if FW_REGION == INTL && FW_INTL_VERSION < 3
            state->status->connectedMask &= ~(1 << i);
            state->status->sendMask &= ~(1 << i);
        #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
            state->status->connectedMask = state->status->connectedMask & ~(1 << i);
            state->status->sendMask = state->status->sendMask & ~(1 << i);
        #endif
        }
    }
    response = DriverCommand00(work, 1);
    if (response->result) {
        ReportEndParentError(0, response->result);
        return;
    }
    response = DriverCommand302(work);
    if (response->result) {
        ReportEndParentError(0x302, response->result);
        return;
    }
    state->status->state = 2;
    state->status->sendSize = 0;
    state->status->receiveSize = 0;
    reply = BeginRadioReply();
    reply->command = 9;
    reply->result = RADIO_SUCCESS;
    SendRadioReply(reply);
}

static void ReportEndParentError(u16 operation, u16 error)
{
    struct RadioReply *reply = BeginRadioReply();
    reply->command = 9;
    reply->result = RADIO_FAILURE;
    reply->operation = operation;
    reply->error = error;
    SendRadioReply(reply);
}
