#include "radio_service.h"

struct Command30Request {
    u16 command, first, second, channel, fourth;
};

static void ReportCommand30Error(u16 operation, u16 error);
static void ReportParameterError(u16 operation, u16 error);
static void ReportCommand25Error(u16 operation, u16 error);

void HandleRadioCommand30(struct RadioPacket *packet)
{
    u16 work[256];
    unsigned char payload[16];
    struct WirelessState *state = GetWirelessService()->state;
    struct DriverReply *response = DriverCommand308(work);
    struct Command30Request *request = (struct Command30Request *)packet;
    struct RadioReply *reply;
    u16 mode, first, second, channel, fourth, low, high;

    if (response->result) {
        ReportCommand30Error(0x308, response->result);
        return;
    }
    mode = response->data[0];
    state->status->role = 2;
    if (mode == 16) {
        if (!PrepareRadioDriver(10, work))
            return;
        response = DriverCommand303(work);
        if (response->result) {
            ReportCommand30Error(0x303, response->result);
            return;
        }
        state->status->state = 3;
        response = DriverCommand01(work, 1, 0, 1);
        if (response->result) {
            ReportCommand30Error(1, response->result);
            return;
        }
    }

    first = request->first;
    second = request->second;
    channel = request->channel;
    fourth = request->fourth;
    FillRadioBytes(payload, 0, sizeof(payload));
    payload[0] = channel;
    response = DriverCommand0A(work, first, second, fourth, payload);
    if (response->result) {
        ReportCommand30Error(10, response->result);
        return;
    }
    low = response->data[1] & 255;
    high = response->data[1] >> 8;
    response = DriverCommand302(work);
    if (response->result) {
        ReportCommand30Error(0x302, response->result);
        return;
    }
    state->status->state = 2;
    reply = BeginRadioReply();
    reply->command = 30;
    reply->result = RADIO_SUCCESS;
    reply->values[0] = low;
    reply->values[1] = high;
    SendRadioReply(reply);
}

static void ReportCommand30Error(u16 operation, u16 error)
{
    struct RadioReply *reply = BeginRadioReply();
    reply->command = 30;
    reply->result = RADIO_FAILURE;
    reply->operation = operation;
    reply->error = error;
    SendRadioReply(reply);
}

void HandleRadioSetParameters(struct RadioPacket *packet)
{
    u16 work[256];
    struct DriverReply *response;
    struct RadioReply *reply;

    GetWirelessService();
    response = SetRadioPeerLifetime(work, packet->arguments[0], packet->arguments[1], packet->arguments[2]);
    if (response->result) {
        ReportParameterError(0x211, response->result);
        return;
    }
    reply = BeginRadioReply();
    reply->command = 29;
    reply->result = RADIO_SUCCESS;
    SendRadioReply(reply);
}

/* Command 29 reports a driver error under ID 7.
 * 命令 29 的驱动错误沿用命令号 7 上报。 */
static void ReportParameterError(u16 operation, u16 error)
{
    struct RadioReply *reply = BeginRadioReply();
    reply->command = 7;
    reply->result = RADIO_FAILURE;
    reply->operation = operation;
    reply->error = error;
    SendRadioReply(reply);
}

void HandleRadioCommand25(struct RadioPacket *packet)
{
    u16 work[256];
    struct DriverReply *response;
    struct RadioReply *reply;

    GetWirelessService();
    response = SetRadioBeaconReporting(work, packet->arguments[0]);
    if (response->result) {
        ReportCommand25Error(0x215, response->result);
        return;
    }
    reply = BeginRadioReply();
    reply->command = 25;
    reply->result = RADIO_SUCCESS;
    SendRadioReply(reply);
}

static void ReportCommand25Error(u16 operation, u16 error)
{
    struct RadioReply *reply = BeginRadioReply();
    reply->command = 25;
    reply->result = RADIO_FAILURE;
    reply->operation = operation;
    reply->error = error;
    SendRadioReply(reply);
}

void HandleRadioSetGameInfo(struct RadioPacket *packet)
{
    u16 work[256];
    unsigned char data[128];
    struct RadioStatus *status = GetWirelessService()->state->status;
    struct DriverReply *response;
    struct RadioReply *reply;
    unsigned char flags;

    status->config.gameInfo = (void *)packet->arguments[0];
    status->config.gameInfoSize = packet->arguments[1];
    status->config.groupLow = packet->arguments[2];
    status->config.groupHigh = packet->arguments[3];
    status->config.sequence = packet->arguments[4];
    flags = packet->arguments[5];
    status->config.entry = (flags & 1) ? 1 : 0;
    status->config.field10 = (flags & 2) ? 1 : 0;
    status->config.field12 = (flags & 4) ? 1 : 0;
    status->config.field14 = (flags & 8) ? 1 : 0;
    BuildRadioGameInfo(data, &status->config);
    response = SetDriverGameInfo(work, status->config.gameInfoSize + 16, data);
    reply = BeginRadioReply();
    reply->command = 24;
    reply->result = response->result == 0 ? RADIO_SUCCESS : RADIO_FAILURE;
    if (response->result) {
        reply->operation = 0x245;
        reply->error = response->result;
    }
    SendRadioReply(reply);
}

void HandleRadioEndTransfer(struct RadioPacket *packet)
{
    struct RadioStatus *status = GetWirelessService()->state->status;
    struct RadioReply *reply;

    status->transferring = 0;
    if (status->state == RADIO_CHILD_TRANSFER)
        status->state = RADIO_CHILD;
    else if (status->state == RADIO_PARENT_TRANSFER)
        status->state = RADIO_PARENT;
    reply = BeginRadioReply();
    reply->command = 16;
    reply->result = RADIO_SUCCESS;
    SendRadioReply(reply);
}

void HandleRadioSend(struct RadioPacket *packet)
{
    struct WirelessService *service = GetWirelessService();
    void *data = (void *)packet->arguments[0];
    u16 size = packet->arguments[1];
    u16 receivers = packet->arguments[2];
    u16 port = packet->arguments[3];
    u16 priority = packet->arguments[4];
    RadioCallback callback = (RadioCallback)packet->arguments[5];
    void *arg = (void *)packet->arguments[6];
    int result;

    /* A child can only send to the parent. Queued sends report completion later.
     * 子机只能发给主机，已入队的请求在发送完成后回报。 */
    if (service->state->status->playerId)
        receivers = 1;
    result = QueueRadioSend(priority, port, receivers, data, size, callback, arg);
    if (result != RADIO_QUEUED) {
        struct SendEvent *event = BeginRadioReply();
        event->command = 129;
        event->result = result;
        event->state = 20;
        event->port = port;
        event->receivers = receivers;
        event->size = size;
        event->data = data;
        event->callback = callback;
        event->arg = arg;
        event->sequence = 0xffff;
        SendRadioReply(event);
    }
}
