#include "radio_service.h"

#define WIFI_CONFIG_124 (*(volatile u16 *)0x04808124)
#define WIFI_CONFIG_128 (*(volatile u16 *)0x04808128)
#define WIFI_CONFIG_150 (*(volatile u16 *)0x04808150)

void CopyDriverInfo(const void *src, void *dst, u32 size);
u16 SelectScanChannels(u16 available);
static void ConfigureRadioRegisters(void);

int StartRadioHardware(u16 *operation, u16 *error)
{
    u16 work[256];
    struct WirelessState *state = GetWirelessService()->state;
    struct DriverReply *response;
    u16 channels;

    response = DriverCommand304(work);
    if (response->result) {
        *operation = 0x304;
        *error = response->result;
        return 0;
    }
    response = DriverCommand302(work);
    if (response->result) {
        *operation = 0x302;
        *error = response->result;
        return 0;
    }
    ConfigureRadioRegisters();
    response = DriverCommand283(work);
    if (response->result) {
        *operation = 0x283;
        *error = response->result;
        return 0;
    }
    /* Drop bit zero before selecting the ARM9 scan set. / 去掉位 0，再选取 ARM9 的扫描信道。 */
    channels = response->data[0];
    state->status->driverChannels = channels;
    state->status->channels = SelectScanChannels(channels >> 1);

    /* V1 ignores this reply. / V1 不检查此命令的结果。 */
    SetRadioPeerLifetime(work, 0xffff, 40, 5);
    state->status->rateMode = 2;
    state->status->shortPreamble = 1;
    response = QueryRadioVersion(work);
    if (response->result) {
        *operation = 0x306;
        *error = response->result;
        return 0;
    }
    CopyDriverInfo(response->data, state->status->driverVersion, sizeof(state->status->driverVersion));
    state->status->wirelessId = response->data[4];
    state->status->basebandReg0 = response->data[5];
    state->status->configCrc = response->data[6];
    state->status->rfType = response->data[7];
    response = DriverCommand281(work);
    if (response->result) {
        *operation = 0x281;
        *error = response->result;
        return 0;
    }
    SwapRadioAddress(state->status->localAddress, response->data);
    response = SetRadioBeaconReporting(work, 1);
    if (response->result) {
        *operation = 0x215;
        *error = response->result;
        return 0;
    }
    return 1;
}

static void ConfigureRadioRegisters(void)
{
    WIFI_CONFIG_124 = 200;
    WIFI_CONFIG_128 = 2000;
    WIFI_CONFIG_150 = 0x202;
}

void HandleRadioDisable(struct RadioPacket *packet)
{
    struct WirelessState *state = GetWirelessService()->state;
    struct RadioReply *reply;

    if (state->status->state != 1) {
        reply = BeginRadioReply();
        reply->command = 4;
        reply->result = 3;
        SendRadioReply(reply);
        return;
    }
    RadioSetLedPattern(1);
    state->status->state = 0;
    reply = BeginRadioReply();
    reply->command = 4;
    reply->result = RADIO_SUCCESS;
    SendRadioReply(reply);
}

void HandleRadioEnable(struct RadioPacket *packet)
{
    struct WirelessService *service = GetWirelessService();
    struct WirelessState *state;
    struct RadioReply *reply;

    service->state = (struct WirelessState *)packet->arguments[0];
    state = service->state;
    state->status = (struct RadioStatus *)packet->arguments[1];
    state->response = (void *)packet->arguments[2];
    InitRadioTransferState();
    RadioSetLedPattern(15);
    state->status->state = 1;
    reply = BeginRadioReply();
    reply->command = 3;
    reply->result = RADIO_SUCCESS;
    SendRadioReply(reply);
}
