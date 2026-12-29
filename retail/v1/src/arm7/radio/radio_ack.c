#include "wl_service_calls.h"
#include "radio_frame.h"

#define RADIO_CLOCK_LOW (*(volatile u16 *)0x048080f8)
#define RADIO_CLOCK_HIGH (*(volatile u16 *)0x048080fa)

int MatchesLocalAddress(const u16 *address);
u32 DisableRadioAckIrq(void);
void RestoreIdleAckIrq(u32 mask);
void RestoreRadioAckIrq(u32 mask);
extern u32 ChildSendCommand;

static inline u16 ReadAckClock(void)
{
    u16 first, low, high;

    first = RADIO_CLOCK_LOW;
    high = RADIO_CLOCK_HIGH;
    low = RADIO_CLOCK_LOW;

    /* Reread the high half on carry. / 低半字回绕时重读高半字。 */
    if (first > low)
        high = RADIO_CLOCK_HIGH;
    return (high << 12) | (low >> 4);
}

void HandleRadioEvent185(struct DriverMessage *message)
{
    struct RadioFrame *frame = (void *)message->data;
    int retry;
    int timeout;
    u32 mask;
    int selected;
    int failed;
    struct FrameReply *reply;
    struct RadioStatus *status = GetWirelessService()->state->status;

    retry = 0;
    if (!status->transferring)
        return;
    /* Only a timeout notification has no payload. / 超时通知不携带确认帧。 */
    if (!message->words) {
        timeout = 1;
        if ((short)(ReadAckClock() - status->ackDeadline) <= 0)
            return;
    } else {
        timeout = 0;
    }
    mask = DisableRadioAckIrq();
    if (!status->awaitingAck) {
        RestoreIdleAckIrq(mask);
        return;
    }
    status->awaitingAck = 0;
    selected = status->selected;
    CancelRadioAckAlarm(&status->transferAlarm);
    RestoreRadioAckIrq(mask);

    failed = 1;
    if (status->checkAck && (timeout || !(frame->mask & (1 << status->playerId))))
        failed = 0;
    if (status->checkAck)
        status->checkAck = 0;
    if (status->finishSend) {
        status->finishSend = 0;
        retry = FinishRadioSend(timeout, failed ? 1 : 0);
    }
    reply = BeginRadioReply();
    reply->command = 14;
    if (!selected)
        reply->result = 13;
    else if (timeout)
        reply->result = 9;
    else if (frame->mask & (1 << status->playerId))
        reply->result = 15;
    else
        reply->result = RADIO_SUCCESS;
    reply->operation = 13;
    reply->frame = 0;
    if (!timeout) {
        reply->timestamp = frame->timestamp;
        reply->quality = frame->quality.value;
        SwapRadioAddress(reply->destination, frame->destination);
        SwapRadioAddress(reply->source, frame->source);
        reply->sequenceControl = frame->sequenceControl;
        reply->replyTime = frame->replyTime;
        reply->mask = frame->mask;
    }
    SendRadioReply(reply);

    if (!selected)
        return;
    /* Command 38 schedules another child transmission. / 命令 38 让子机再次发送。 */
    if (retry == 1 || !status->lastRound) {
        struct WirelessService *service = GetWirelessService();
        ChildSendCommand = 38;
        status->lastRound = 0;
        status->childSendPending = 0;
        status->broadcast = 0;
        if (!RadioSendMessage(&service->commands, &ChildSendCommand, 0) && service->state) {
            struct RadioReply *error = BeginRadioReply();
            error->command = 0x80;
            error->result = 8;
            error->operation = 22;
            error->error = 38;
            SendRadioReply(error);
        }
    } else {
        status->lastRound = 0;
        status->childSendPending = 1;
        status->broadcast = 0;
    }
}

void HandleRadioEvent180(struct DriverMessage *message)
{
    struct RadioStatus *status = GetWirelessService()->state->status;
    struct RadioFrame *frame;
    struct RadioFrame *copy;
    struct FrameReply *reply;

    status->signal = RecordRadioSignal(message);
    frame = (void *)message->data;
    if (MatchesLocalAddress(frame->source) == 1)
        return;
    /* Alternate buffers only for remote frames. / 收到其他站点的帧后才切换缓冲区。 */
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    status->frameIndex ^= 1;
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    status->frameIndex = status->frameIndex ^ 1;
#endif
    copy = status->frames[status->frameIndex];
    CopyRadioPayload(GetWirelessService()->dma, frame, copy, (frame->size + 45) & ~1);
    SwapRadioAddress(copy->destination, frame->destination);
    SwapRadioAddress(copy->source, frame->source);
    reply = BeginRadioReply();
    reply->command = 17;
    reply->result = RADIO_SUCCESS;
    reply->operation = 15;
    reply->frame = copy;
    SendRadioReply(reply);
}
