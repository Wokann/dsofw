#include "radio_service.h"

static void ReportResetError(u16 operation, u16 error);
static void ReportEndError(u16 operation, u16 error);
static void ReportConfigError(u16 operation, u16 error);

void ClearParentGameInfo(u16 value, void *dst, u32 bytes);
void ClearParentSsid(u16 value, void *dst, u32 bytes);
static void ReportStartParentError(u16 operation, u16 error);

void HandleRadioStartParent(struct RadioPacket *packet)
{
    u32 buffer[128];
    unsigned char info[128];
    u16 ssid[16];
    volatile u16 zero, clear;
    u16 *work = (u16 *)buffer;
    struct WirelessState *state = GetWirelessService()->state;
    struct DriverReply *response;
    struct RadioReply *reply;
    struct RadioConfig *config;

    state->status->role = 1;
    state->status->playerId = 0;
    state->status->connectedMask = 0;
    state->status->sendMask = 0;
    if (!PrepareRadioDriver(8, work))
        return;
    response = DriverCommand303(work);
    if (response->result) {
        ReportStartParentError(0x303, response->result);
        return;
    }
    response = DriverCommand01(work, 1, 0, 1);
    if (response->result) {
        ReportStartParentError(1, response->result);
        return;
    }

    config = &state->status->config;
    zero = 0;
    ClearParentGameInfo(zero, info, sizeof(info));
    BuildRadioGameInfo(info, config);
    clear = 0;
    ClearParentSsid(clear, ssid, sizeof(ssid));
    /* The group and sequence occupy the first six SSID bytes. / SSID 前六字节是组标识和序号。 */
    ssid[0] = config->groupLow;
    ssid[1] = config->groupHigh;
    ssid[2] = config->sequence;
    ssid[3] = 0;
    response = StartDriverNetwork(work, sizeof(ssid), ssid, config->beaconPeriod,
                               2, config->channel, 3, 3, config->gameInfoSize + 16, info);
    if (response->result) {
        ReportStartParentError(9, response->result);
        return;
    }

    state->status->sendSize = config->parentSize + 4 + (config->field12 ? 42 : 0);
    state->status->receiveSize = config->childSize + 2 + (config->field12 ? 6 : 0);
    reply = BeginRadioReply();
    state->status->state = RADIO_PARENT;
    reply->command = 8;
    reply->result = RADIO_SUCCESS;
    reply->values[0] = 0;
    SendRadioReply(reply);
}

static void ReportStartParentError(u16 operation, u16 error)
{
    struct RadioReply *reply = BeginRadioReply();
    reply->command = 8;
    reply->result = RADIO_FAILURE;
    reply->values[0] = 0;
    reply->operation = operation;
    reply->error = error;
    SendRadioReply(reply);
}

void HandleRadioConfigureParent(struct RadioPacket *packet)
{
    u16 work[256];
    struct WirelessState *state = GetWirelessService()->state;
    struct RadioReply *reply;
    struct DriverReply *response;

    CopyRadioPayload(GetWirelessService()->dma, (const void *)packet->arguments[0],
                     &state->status->config, sizeof(struct RadioConfig));
    if (!((1u << state->status->config.channel) & state->status->driverChannels)) {
        reply = BeginRadioReply();
        reply->command = 7;
        reply->result = 6;
        SendRadioReply(reply);
        return;
    }
    response = SetRadioPeerLimit(work, state->status->config.capacity);
    if (response->result) {
        ReportConfigError(0x212, response->result);
        return;
    }
    reply = BeginRadioReply();
    reply->command = 7;
    reply->result = RADIO_SUCCESS;
    SendRadioReply(reply);
}

static void ReportConfigError(u16 operation, u16 error)
{
    struct RadioReply *reply = BeginRadioReply();
    reply->command = 7;
    reply->result = RADIO_FAILURE;
    reply->operation = operation;
    reply->error = error;
    SendRadioReply(reply);
}

void HandleRadioEnd(struct RadioPacket *packet)
{
    u16 work[256];
    struct WirelessState *state = GetWirelessService()->state;
    struct RadioReply *reply;
    struct DriverReply *response;

    if (state->status->state != 2) {
        reply = BeginRadioReply();
        reply->command = 2;
        reply->result = 3;
        SendRadioReply(reply);
        return;
    }
    response = DriverCommand301(work);
    if (response->result) {
        ReportEndError(0x301, response->result);
        return;
    }
    state->status->state = 1;
    RadioSetLedPattern(1);
    state->status->state = 0;
    reply = BeginRadioReply();
    reply->command = 2;
    reply->result = RADIO_SUCCESS;
    SendRadioReply(reply);
}

static void ReportEndError(u16 operation, u16 error)
{
    struct RadioReply *reply = BeginRadioReply();
    reply->command = 2;
    reply->result = RADIO_FAILURE;
    reply->operation = operation;
    reply->error = error;
    SendRadioReply(reply);
}

void HandleRadioReset(struct RadioPacket *packet)
{
    u16 buffer[256], address[4];
    struct WirelessState *state = GetWirelessService()->state;
    struct RadioReply *reply;
    struct DriverReply *response;
    u16 mode, role;
    u16 *work = buffer;

    state->status->transferring = 0;
    state->status->field18 = 0;
    state->status->field14 = 0;
    response = DriverCommand308(work);
    if (response->result) {
        ReportResetError(0x308, response->result);
        return;
    }
    mode = response->data[0];
    response = DriverCommand284(work);
    if (response->result) {
        /* V1 reports both query failures as 0x308. / 两次查询失败均上报 0x308。 */
        ReportResetError(0x308, response->result);
        return;
    }
    role = response->data[0];

    /* Each mode joins the reset sequence at a different step.
     * 当前模式决定从哪一步开始复位，之后依次执行。 */
    switch (mode) {
    case 0x30:
    case 0x40:
        if (role == 2 || role == 3) {
            SwapRadioAddress(address, state->status->parentAddress);

        #if FW_REGION == INTL && FW_INTL_VERSION < 3
            response = DisconnectStation(work, address, 3);
            if (response->result) {
                ReportResetError(5, response->result);
                return;
            }
        #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
            /* Continue reset even if the station has already disconnected.
             * 即使断开请求失败，仍继续执行复位。 */
            DisconnectStation(work, address, 3);
        #endif
        }
        /* fall through */
    case 0x20:
        response = DriverCommand00(work, 1);
        if (response->result) {
            ReportResetError(0, response->result);
            return;
        }
        /* fall through */
    case 0:
        response = DriverCommand302(work);
        if (response->result) {
            ReportResetError(0x302, response->result);
            return;
        }
        /* fall through */
    case 0x10:
        if (!role) {
            response = DriverCommand309(work, 0, 0, 20, 1);
            if (response->result) {
                ReportResetError(0x309, response->result);
                return;
            }
        }
    }
    state->status->state = 2;
    reply = BeginRadioReply();
    reply->command = 1;
    reply->result = RADIO_SUCCESS;
    SendRadioReply(reply);
}

static void ReportResetError(u16 operation, u16 error)
{
    struct RadioReply *reply = BeginRadioReply();
    reply->command = 1;
    reply->result = RADIO_FAILURE;
    reply->operation = operation;
    reply->error = error;
    SendRadioReply(reply);
}
