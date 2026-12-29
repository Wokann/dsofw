#include "radio_driver.h"

void HandleRadioInitialize(struct RadioPacket *packet)
{
    struct WirelessService *service = GetWirelessService();
    struct WirelessState *state;
    struct RadioReply *reply;
    u16 operation, error;

    /* ARM9 supplies the shared system, status and reply buffers in that order.
     * ARM9 依次传入系统区、状态区和回复缓冲区。 */
    service->state = (struct WirelessState *)packet->arguments[0];
    state = service->state;
    state->status = (struct RadioStatus *)packet->arguments[1];
    state->response = (void *)packet->arguments[2];
    InitRadioTransferState();
    RadioSetLedPattern(15);
    state->status->state = 1;
    if (!StartRadioHardware(&operation, &error)) {
        reply = BeginRadioReply();
        reply->command = 0;
        reply->result = RADIO_FAILURE;
        reply->operation = operation;
        reply->error = error;
        SendRadioReply(reply);
        return;
    }
    state->status->state = 2;
    reply = BeginRadioReply();
    reply->command = 0;
    reply->result = RADIO_SUCCESS;
    SendRadioReply(reply);
}

struct DriverReply *DriverCommand00(u16 *work, u16 value)
{
    struct DriverMessage *request = (struct DriverMessage *)work;

    InitRequest(request, 0);
    request->words = 1;
    request->data[0] = value;
    return ExchangeRequest(request, 1);
}

struct DriverReply *DriverCommand01(u16 *work, u16 a, u16 b, u16 c)
{
    struct DriverMessage *request = (struct DriverMessage *)work;

    InitRequest(request, 1);
    request->words = 3;
    request->data[0] = a;
    request->data[1] = b;
    request->data[2] = c;
    return ExchangeRequest(request, 1);
}
