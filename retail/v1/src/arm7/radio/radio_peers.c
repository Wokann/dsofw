#include "wl_service_calls.h"
#include "radio_service.h"

struct StationRequest {
    u32 command;
    u16 address[3];
};

extern struct StationRequest RejectedStation;

void CopyStationAddress(const void *src, void *dst, u32 bytes);
void FillPeerSequences(u16 value, void *dst, u32 size);
void CopyPeerSsid(const void *src, void *dst, u32 size);

void HandleRadioPeerJoined(struct DriverMessage *message)
{
    struct RadioStatus *status = GetWirelessService()->state->status;
    struct PeerEvent *peer;
    struct DriverAssociationEvent *joined = (struct DriverAssociationEvent *)message;
    volatile u16 initial;
#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    u16 player = joined->associationId;

    if (!player || player >= 16)
        return;
#endif

    /* Queue a rejection when entry is closed. / 禁止加入时，排队请求驱动拒绝该站点。 */
    if (!status->config.entry) {
        RejectedStation.command = 34;
        CopyStationAddress(joined->address, RejectedStation.address, 6);
        if (!RadioSendMessage(&GetWirelessService()->commands, &RejectedStation, 0)) {
            struct RadioReply *reply = BeginRadioReply();
            reply->command = 0x80;
            reply->result = 8;
            reply->operation = 22;
            reply->error = 34;
            SendRadioReply(reply);
        }
        return;
    }
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    SwapRadioAddress(status->childAddresses[joined->associationId - 1], joined->address);
    status->connectedMask |= 1 << joined->associationId;
    /* The driver resets 32 bytes at a 16-byte stride. / 每个槽间隔 16 字节，这里重置 32 字节。 */
    initial = 1;
    FillPeerSequences(initial, status->sequences[joined->associationId], 32);
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    SwapRadioAddress(status->childAddresses[player - 1], joined->address);
    status->connectedMask = status->connectedMask | (1 << player);
    initial = 1;
    FillPeerSequences(initial, status->sequences[player], sizeof(status->sequences[player]));
#endif

    peer = BeginRadioReply();
    peer->command = 8;
    peer->result = RADIO_SUCCESS;
    peer->state = RADIO_PEER_CONNECTED;
    SwapRadioAddress(peer->address, joined->address);
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    peer->player = joined->associationId;
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    peer->player = player;
#endif
    CopyPeerSsid(joined->ssid + 8, peer->ssid, sizeof(peer->ssid));
    SendRadioReply(peer);
}

void HandleRadioPeerLeft(struct DriverMessage *message)
{
    struct RadioStatus *status = GetWirelessService()->state->status;

    if (status->state == RADIO_PARENT || status->state == RADIO_PARENT_TRANSFER) {
        u16 address[3];
        u16 player;
        int i;
        struct PeerEvent *peer;

        SwapRadioAddress(address, message->data);
        player = 0;
        for (i = 0; i < 15; i++) {
            if (address[0] == status->childAddresses[i][0]
                && address[1] == status->childAddresses[i][1]
                && address[2] == status->childAddresses[i][2]) {
                player = i + 1;

            #if FW_REGION == INTL && FW_INTL_VERSION < 3
                status->connectedMask &= ~(1 << player);
                status->sendMask &= ~(1 << player);
            #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
                status->connectedMask = status->connectedMask & ~(1 << player);
                status->sendMask = status->sendMask & ~(1 << player);
            #endif

                status->childAddresses[i][0] = 0;
                status->childAddresses[i][1] = 0;
                status->childAddresses[i][2] = 0;
                break;
            }
        }
        if (!player)
            return;
        peer = BeginRadioReply();
        peer->command = 8;
        peer->result = RADIO_SUCCESS;
        peer->state = RADIO_PEER_DISCONNECTED;
        peer->reason = message->data[3];
        peer->player = player;
        SwapRadioAddress(peer->address, message->data);
        SendRadioReply(peer);
    } else {
        struct ConnectionResponse *reply = BeginRadioReply();
        reply->command = 12;
        reply->result = RADIO_SUCCESS;
        reply->state = RADIO_PEER_DISCONNECTED;
        reply->reason = message->data[3];
        reply->playerId = status->playerId;
        status->sendSize = 0;
        status->receiveSize = 0;
        SendRadioReply(reply);
    }
}

void HandleRadioEvent84(struct DriverMessage *message)
{
    struct RadioReply *reply = BeginRadioReply();
    reply->command = 0x80;
    reply->result = RADIO_SUCCESS;
    reply->operation = 19;
    SendRadioReply(reply);
}
