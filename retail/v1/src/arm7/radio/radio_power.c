#include "radio_service.h"

u32 DisableRadioIrq(void);
u32 RestoreRadioIrq(u32 mask);

void HandleRadioSetFrequency(struct RadioPacket *packet)
{
    struct RadioStatus *status = GetWirelessService()->state->status;
    u16 frequency = packet->arguments[0];
    struct RadioReply *reply;
    u32 mask;

    if (!frequency)
        frequency = 16;
    mask = DisableRadioIrq();
    status->frequency = frequency;
    if (status->roundsLeft > frequency)
        status->roundsLeft = frequency;
    RestoreRadioIrq(mask);
    reply = BeginRadioReply();
    reply->command = 35;
    reply->result = RADIO_SUCCESS;
    SendRadioReply(reply);
}

void HandleRadioPowerOff(struct RadioPacket *packet)
{
    u16 work[256];
    struct WirelessState *state = GetWirelessService()->state;
    struct RadioReply *reply;
    struct DriverReply *response;

    if (state->status->state != 2) {
        reply = BeginRadioReply();
        reply->command = 6;
        reply->result = 3;
        SendRadioReply(reply);
        return;
    }
    response = DriverCommand301(work);
    if (response->result) {
        reply = BeginRadioReply();
        reply->command = 6;
        reply->result = RADIO_FAILURE;
        reply->operation = 0x301;
        reply->error = response->result;
        SendRadioReply(reply);
        return;
    }
    state->status->state = 1;
    reply = BeginRadioReply();
    reply->command = 6;
    reply->result = RADIO_SUCCESS;
    SendRadioReply(reply);
}

void HandleRadioPowerOn(struct RadioPacket *packet)
{
    struct WirelessState *state = GetWirelessService()->state;
    struct RadioReply *reply;
    u16 operation, error;

    if (state->status->state != 1) {
        reply = BeginRadioReply();
        reply->command = 5;
        reply->result = 3;
        SendRadioReply(reply);
        return;
    }
    if (!StartRadioHardware(&operation, &error)) {
        reply = BeginRadioReply();
        reply->command = 5;
        reply->result = RADIO_FAILURE;
        reply->operation = operation;
        reply->error = error;
        SendRadioReply(reply);
        return;
    }
    state->status->state = 2;
    reply = BeginRadioReply();
    reply->command = 5;
    reply->result = RADIO_SUCCESS;
    SendRadioReply(reply);
}
