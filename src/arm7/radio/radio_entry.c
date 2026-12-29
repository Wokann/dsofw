#include "radio_service.h"

void CopyStationRequest(const void *src, void *dst, u32 size);

void HandleRadioRejectStation(struct RadioPacket *packet)
{
    u32 work[128];
    u16 address[3];
    struct DriverReply *response;
    struct RadioReply *reply;

    CopyStationRequest(packet->arguments, address, sizeof(address));
    response = DisconnectStation((u16 *)work, address, 19);
    reply = BeginRadioReply();
    reply->command = 34;
    if (!response->result) {
        reply->result = RADIO_SUCCESS;
    } else {
        reply->result = RADIO_FAILURE;
        reply->operation = 5;
        reply->error = response->result;
    }
    SendRadioReply(reply);
}

void HandleRadioSetEntry(struct RadioPacket *packet)
{
    struct RadioStatus *status = GetWirelessService()->state->status;
    u32 work[128];
    u32 info[32];
    struct DriverReply *response;
    struct RadioReply *reply;

    /* Publish the new entry flag in the game header. / 将新的加入许可写入广播的游戏信息头。 */
    status->config.entry = packet->arguments[0];
    BuildRadioGameInfo(info, &status->config);
    response = SetDriverGameInfo((u16 *)work,
                                 status->config.gameInfoSize + sizeof(struct ScanGameInfo), info);
    reply = BeginRadioReply();
    reply->command = 33;
    if (!response->result) {
        reply->result = RADIO_SUCCESS;
    } else {
        reply->result = RADIO_FAILURE;
        reply->operation = 0x245;
        reply->error = response->result;
    }
    SendRadioReply(reply);
}
