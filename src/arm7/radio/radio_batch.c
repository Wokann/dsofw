#include "wl_service_calls.h"
#include "radio_frame.h"

struct ParentSendRequest {
    u32 command, receivers;
};

extern struct DropRequest ParentDrop;
extern struct ParentSendRequest ParentSend;
u32 DisableRadioBatchIrq(void);
void RestoreRadioBatchIrq(u32 mask);
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    static u16 UpdateRadioSignalLevel(struct DriverMessage *message, u16 failed, u16 useSendMask);
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    static void RecordBatchSignal(struct DriverMessage *message, u16 failed, u16 useSendMask);
#endif

void HandleRadioEvent184(struct DriverMessage *message)
{
    struct RadioStatus *status = GetWirelessService()->state->status;
    struct ParentBatch *batch;
    struct ChildFrame *frame;
    struct FrameReply *reply;
    u16 i;
    int retry = 0;
    u32 mask;
    int more;

    if (!status->transferring)
        return;

#if FW_REGION == INTL && FW_INTL_VERSION < 3
    batch = (void *)status->receive[status->receiveIndex];
    CopyRadioPayload(GetWirelessService()->dma, message->data, batch, status->receiveBytes);
    status->signal = UpdateRadioSignalLevel(message, batch->failed, status->useSendMask);
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    /* V3 reuses the drop request buffer for parent retries.
     * V3 复用断开请求缓冲区来请求父机重发。 */
    if (message->data[1]) {
        ParentDrop.command = 39;
        ParentDrop.mask = status->lastParentMask;
        if (!RadioSendMessage(&GetWirelessService()->commands, &ParentDrop, 0)) {
            struct RadioReply *error = BeginRadioReply();
            error->command = 0x80;
            error->result = 8;
            error->operation = 22;
            error->error = 39;
            SendRadioReply(error);
        }
        return;
    }
    batch = (void *)status->receive[status->receiveIndex];
    CopyRadioPayload(GetWirelessService()->dma, message->data, batch, status->receiveBytes);
    RecordBatchSignal(message, batch->failed, status->useSendMask);
    status->signal = AverageRadioSignalLevel();
#endif

    /* Slots have a fixed stride, independent of payload length. / 槽位间距不随有效载荷长度改变。 */
    frame = (void *)batch->frames;
    for (i = 0; i < batch->count; i++, frame = (void *)((u8 *)frame + batch->stride)) {
        if (frame->size >= 2 && frame->size != 0xffff) {
            frame->size -= 2;
        #if FW_REGION == INTL && FW_INTL_VERSION < 3
            status->sendMask |= 1 << frame->player;
        #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
            status->sendMask = status->sendMask | (1 << frame->player);
        #endif
            if (frame->size)
                ReceiveRadioFrame(frame->player, frame->header, frame->payload, frame->size, batch);
        }
    }
    FinishRadioSend(0, batch->failed);
    if (batch->failed && !status->option3 && status->frequency)
        retry = 1;
    reply = BeginRadioReply();
    reply->command = 14;
    reply->result = RADIO_SUCCESS;
    reply->operation = 11;
    reply->frame = batch;
    SendRadioReply(reply);
    WaitForRadioReply();

#if FW_REGION == INTL && FW_INTL_VERSION < 3
    if (message->data[1] && !status->option4) {
        ParentDrop.command = 36;
        ParentDrop.mask = message->data[1];
        if (!RadioSendMessage(&GetWirelessService()->commands, &ParentDrop, 0)) {
            struct RadioReply *reply = BeginRadioReply();
            reply->command = 0x80;
            reply->result = 8;
            reply->operation = 22;
            reply->error = 36;
            SendRadioReply(reply);
        }
    }
    status->receiveIndex ^= 1;
    mask = DisableRadioBatchIrq();
    if (!retry)
        status->roundsLeft--;
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    status->receiveIndex = status->receiveIndex ^ 1;
    mask = DisableRadioBatchIrq();
    if (!retry)
        status->roundsLeft = status->roundsLeft - 1;
#endif

    more = status->roundsLeft ? 1 : 0;
    RestoreRadioBatchIrq(mask);

    if (more) {
        u32 receivers = retry == 1 ? message->data[0] : 0xffff;
        struct WirelessService *service = GetWirelessService();
        ParentSend.command = 37;
        ParentSend.receivers = receivers;
        if (!RadioSendMessage(&service->commands, &ParentSend, 0) && service->state) {
            struct RadioReply *error = BeginRadioReply();
            error->command = 0x80;
            error->result = 8;
            error->operation = 22;
            error->error = 37;
            SendRadioReply(error);
        }
    }
}

#if FW_REGION == INTL && FW_INTL_VERSION < 3
static u16 UpdateRadioSignalLevel(struct DriverMessage *message, u16 failed, u16 useSendMask)
{
    int i;
    u8 weakest;
    struct WirelessService *service = GetWirelessService();

    if (failed) {
        weakest = 0;
    } else if (message->data[2] < 1) {
        if (useSendMask)
            return RadioSignalLevel(service->signalHistory, 16);
        weakest = 0;
    } else {
        /* Record the weakest child sample. / 每批取最弱的子机信号。 */
        weakest = 255;
        i = 0;
        u8 *frames = (u8 *)&message->data[5];
        for (; i < message->data[2]; i++) {
            struct ChildFrame *frame = (void *)(frames + message->data[3] * i);
            u8 level = DecodeRadioSignal(frame->quality.bytes.signal);
            if (level < weakest)
                weakest = level;
        }
    }
    service->signalHistory[service->signalIndex] = weakest;
    service->signalIndex = (service->signalIndex + 1) & 15;
    return RadioSignalLevel(service->signalHistory, 16);
}
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
static void RecordBatchSignal(struct DriverMessage *message, u16 failed, u16 useSendMask)
{
    int i;
    u32 weakest;

    GetWirelessService();
    weakest = 255;
    if (failed) {
        weakest = 4;
    } else if (message->data[2] < 1) {
        return;
    } else {
        i = 0;
        u8 *frames = (u8 *)&message->data[5];
        for (; i < message->data[2]; i++) {
            struct ChildFrame *frame = (void *)(frames + message->data[3] * i);
            u8 level = DecodeRadioSignal(frame->quality.bytes.signal);
            if (level < weakest)
                weakest = level;
        }
    }
    PushRadioSignal(weakest);
}
#endif
