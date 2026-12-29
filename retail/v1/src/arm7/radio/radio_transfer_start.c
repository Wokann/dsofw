#include "radio_service.h"

struct Command30Request {
    u16 command, first, second, channel, fourth;
};

static void ReportDisconnectError(u16 operation, u16 error);

/* Command 29 reports a driver error under ID 7.
 * 命令 29 的驱动错误沿用命令号 7 上报。 */

#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    u32 DisableTransferIrq(void);
    void RestoreTransferIrq(u32 mask);
#endif

void HandleRadioStartTransfer(struct RadioPacket *packet)
{
    struct RadioStatus *status = GetWirelessService()->state->status;
    unsigned char *receive = (unsigned char *)packet->arguments[0];
    u16 length = packet->arguments[1];
    struct RadioReply *reply;

#if FW_REGION == INTL && FW_INTL_VERSION < 3
    status->transferring = 1;
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    u32 mask;

    status->transferring = 0;
#endif

    status->field0C = 0;
    status->awaitingAck = 0;
    status->lastRound = 0;
    status->childSendPending = 1;
    status->broadcast = 0;
    status->pollAll = 0;
    status->pollCountdown = 60;
    status->sending = 0;
    status->childSent = 0;
    status->checkAck = 0;
    status->finishSend = 0;
    status->selected = 0;
    status->receive[0] = receive;
    status->receiveBytes = length;
    status->receive[1] = receive + length;
    status->receiveIndex = 0;
    status->send = (void *)packet->arguments[2];
    status->sendBytes = packet->arguments[3];
    status->frequency = packet->arguments[4];
    if (!status->frequency)
        status->frequency = 16;
    status->retryCount = packet->arguments[5];
    status->useSendMask = packet->arguments[6] ? 1 : 0;
    status->singlePacket = packet->arguments[7] ? 1 : 0;
    status->option3 = packet->arguments[8] ? 1 : 0;
    status->roundsLeft = 0;
#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    status->lastParentMask = 0;
    status->lastParentHeader = 0;
#endif
    status->option4 = packet->arguments[9] ? 1 : 0;
    InitSendQueue();
    ScheduleRadioTransfer();
    if (status->state == RADIO_CHILD)
        status->state = RADIO_CHILD_TRANSFER;
    else if (status->state == RADIO_PARENT)
        status->state = RADIO_PARENT_TRANSFER;
#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    /* Publish the active state and reply together. / 在同一临界区内启用传输并应答。 */
    mask = DisableTransferIrq();
    status->transferring = 1;
#endif
    reply = BeginRadioReply();
    reply->command = 14;
    reply->result = RADIO_SUCCESS;
    reply->operation = 10;
    SendRadioReply(reply);
#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    RestoreTransferIrq(mask);
#endif
}

void HandleRadioDisconnect(struct RadioPacket *packet)
{
    struct RadioReply *reply;

    if (DisconnectRadioPeers(packet, 0) == 1) {
        reply = BeginRadioReply();
        reply->command = 13;
        reply->result = RADIO_SUCCESS;
        SendRadioReply(reply);
    } else {
        reply = BeginRadioReply();
        reply->command = 13;
        reply->result = RADIO_FAILURE;
        SendRadioReply(reply);
    }
}

int DisconnectRadioPeers(struct RadioPacket *packet, int automatic)
{
    u16 work[256];
    u16 parentAddress[3], childAddress[3];
    struct WirelessState *state = GetWirelessService()->state;
    u16 mask = packet->arguments[0];
    struct DriverReply *response;

    if (state->status->state == RADIO_PARENT_TRANSFER || state->status->state == RADIO_PARENT) {
        /* A parent can remove several children at once. / 主机可一次断开多个子机。 */
    } else if (state->status->state == RADIO_CHILD_TRANSFER || state->status->state == RADIO_CHILD) {
        if (state->status->state == RADIO_CHILD_TRANSFER) {
            state->status->transferring = 0;
            state->status->field18 = 0;
            state->status->inSync = 0;
        }
    } else {
        return 0;
    }

    if (state->status->state == RADIO_CHILD_TRANSFER || state->status->state == RADIO_CHILD) {
        SwapRadioAddress(parentAddress, state->status->parentAddress);
        response = DisconnectStation(work, parentAddress, 3);
        if (response->result) {
            ReportDisconnectError(5, response->result);
            return 0;
        }
        response = DriverCommand00(work, 1);
        if (response->result) {
            ReportDisconnectError(0, response->result);
            return 0;
        }
        state->status->state = 3;
        response = DriverCommand302(work);
        if (response->result) {
            ReportDisconnectError(0x302, response->result);
            return 0;
        }
        state->status->state = 2;
        state->status->transferring = 0;
        state->status->field18 = 0;
        state->status->field14 = 0;
        if (automatic == 1) {
            struct ConnectionResponse *reply = BeginRadioReply();
            reply->command = 12;
            reply->result = RADIO_SUCCESS;
            reply->state = RADIO_PEER_DISCONNECTED;
            reply->reason = 36;
            reply->playerId = state->status->playerId;
            state->status->sendSize = 0;
            state->status->receiveSize = 0;
            SendRadioReply(reply);
        }
    } else {
        int i;
        /* Child IDs 1–15 map to address slots 0–14. / 子机编号 1–15 对应地址槽 0–14。 */
        for (i = 1; i < 16; i++) {
            if ((state->status->connectedMask & mask) & (1 << i)) {
                int bit = 1 << i;
                u16 player = i;
                SwapRadioAddress(childAddress, state->status->childAddresses[i - 1]);
                response = DisconnectStation(work, childAddress, 3);
                if (response->result) {
                    ReportDisconnectError(5, response->result);
                    return 0;
                }
                state->status->connectedMask &= ~bit;
                state->status->sendMask &= ~bit;
                state->status->childAddresses[i - 1L][0] = 0;
                state->status->childAddresses[i - 1L][1] = 0;
                state->status->childAddresses[i - 1L][2] = 0;
                if (automatic == 1) {
                    struct PeerEvent *reply = BeginRadioReply();
                    reply->command = 8;
                    reply->result = RADIO_SUCCESS;
                    reply->state = RADIO_PEER_DISCONNECTED;
                    reply->reason = 36;
                    reply->player = player;
                    SwapRadioAddress(reply->address, childAddress);
                    SendRadioReply(reply);
                }
            }
        }
    }
    return 1;
}

static void ReportDisconnectError(u16 operation, u16 error)
{
    struct RadioReply *reply = BeginRadioReply();
    reply->command = 13;
    reply->result = RADIO_FAILURE;
    reply->operation = operation;
    reply->error = error;
    SendRadioReply(reply);
}
