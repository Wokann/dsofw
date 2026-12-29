#include "radio_frame.h"

u32 DisableRadioReceiveIrq(void);
void RestoreRadioReceiveIrq(u32 mask);
int DivideRadioTicks(int value, int divisor);
int DivideRadioMillis(int value, int divisor);
void SetRadioAckAlarm(struct TimerAlarm *alarm, u64 delay, AlarmHandler handler, void *arg);
void PostRadioAckTimeout(void *arg);

void HandleRadioEvent182(struct DriverMessage *message)
{
    struct RadioStatus *status = GetWirelessService()->state->status;
    struct RadioFrame *frame;
    struct FrameReply *reply;
    u32 mask;
    int missed, selected, pending;
    int delay;
    int finish, check;

#if FW_REGION == INTL && FW_INTL_VERSION < 3
    status->signal = RecordRadioSignal(message);
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    frame = (void *)message->data;
    PushRadioSignal(DecodeRadioSignal(frame->quality.bytes.signal));
    status->signal = AverageRadioSignalLevel();
#endif

    if (!status->transferring)
        return;
    if (status->childSendPending == 1)
        status->childSendPending = 0;
    pending = status->finishSend;
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    status->receiveIndex ^= 1;
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    status->receiveIndex = status->receiveIndex ^ 1;
#endif
    frame = (void *)status->receive[status->receiveIndex];
    CopyRadioPayload(GetWirelessService()->dma, message->data, frame, status->receiveBytes);

    mask = DisableRadioReceiveIrq();
    missed = 0;
    if (status->awaitingAck == 1) {
        missed = 1;
        CancelRadioAckAlarm(&status->transferAlarm);
    }
    status->awaitingAck = 1;
    status->ackDeadline = frame->deadline;
    selected = 1;
    if (!(frame->mask & (1 << status->playerId)))
        selected = 0;
    status->selected = selected;

    delay = ((u16)(frame->deadline - frame->timestamp) + 96) << 4;
    delay = DivideRadioTicks(delay * 33514, 64);
    delay = DivideRadioMillis(delay, 1000);
    SetRadioAckAlarm(&status->transferAlarm, delay, PostRadioAckTimeout, 0);

    finish = (message->data[4] & 0x2800) == 0x2800;
    check = (message->data[4] & 0x6000) == 0x6000;
    if (finish)
        status->childSent = 0;
    status->finishSend = finish ? 1 : 0;
    status->checkAck = check ? 1 : 0;
    RestoreRadioReceiveIrq(mask);

    /* A new frame supersedes an outstanding ACK. / 新帧到达时，上一次确认可能仍未收到。 */
    if (missed) {
        if (pending == 1)
            FinishRadioSend(missed, 0);
        reply = BeginRadioReply();
        reply->command = 14;
        reply->result = 9;
        reply->operation = 13;
        reply->frame = 0;
        SendRadioReply(reply);
    }
    /* Both copies target the same field in V1. / V1 连续两次写入同一个地址字段。 */
    SwapRadioAddress(frame->destination, &message->data[12]);
    SwapRadioAddress(frame->destination, &message->data[15]);
    if (frame->size >= 2) {
    #if FW_REGION == INTL && FW_INTL_VERSION < 3
        frame->size -= 2;
    #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
        frame->size = frame->size - 2;
    #endif
        status->lastRound = (frame->header & 0x8000) ? 1 : 0;
        reply = BeginRadioReply();
        reply->command = 14;
        if (selected)
            reply->result = RADIO_SUCCESS;
        else
            reply->result = 13;
        reply->operation = 12;
        reply->frame = frame;
        SendRadioReply(reply);
        if (frame->size) {
            ReceiveRadioFrame(0, frame->header, frame->payload, frame->size, frame);
            WaitForRadioReply();
        }
    } else {
        frame->size = 0;
        status->lastRound = 0;
        reply = BeginRadioReply();
        reply->command = 14;
        if (selected)
            reply->result = 14;
        else
            reply->result = 13;
        reply->operation = 12;
        reply->frame = frame;
        SendRadioReply(reply);
        WaitForRadioReply();
    }
}
