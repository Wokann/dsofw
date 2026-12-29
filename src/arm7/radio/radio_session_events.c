#include "wl_service_calls.h"
#include "radio_service.h"

extern struct DropRequest SessionDrop;

struct SessionEvent {
    u16 command, result, operation, session, state, size;
    u8 gameInfo[128];
};

u32 DisableRadioEventIrq(void);
void RestoreRadioEventIrq(u32 mask);
void FreeRadioHeapBlock(int arena, int heap, void *block);

void FreeRadioEvent(struct DriverMessage *message)
{
    struct WirelessService *service = GetWirelessService();
    u32 mask = DisableRadioEventIrq();
    FreeRadioHeapBlock(service->arena, service->heap, message);
    RestoreRadioEventIrq(mask);
}

void IgnoreRadioEvent(struct DriverMessage *message)
{
}

void HandleRadioEvent8C(struct DriverMessage *message)
{
    struct PeerEvent *reply = BeginRadioReply();
    reply->command = 8;
    reply->result = RADIO_SUCCESS;
    reply->state = 2;
    SendRadioReply(reply);
}

void HandleRadioEvent8D(struct DriverMessage *message)
{
    struct WirelessService *service = GetWirelessService();
    struct WirelessState *state = service->state;
    struct DriverBeaconEvent *beacon = (struct DriverBeaconEvent *)message;
    struct ScanGameInfo *info = (void *)beacon->gameInfo;
    struct SessionEvent *event;

    if (state->status->state != RADIO_CHILD && state->status->state != RADIO_CHILD_TRANSFER)
        return;
    /* A different session triggers a disconnect request. / 会话号改变时请求断开。 */
    if (state->status->session != info->session) {
        SessionDrop.command = 36;
        SessionDrop.mask = 1;
        if (!RadioSendMessage(&GetWirelessService()->commands, &SessionDrop, 0)) {
            struct RadioReply *reply = BeginRadioReply();
            reply->command = 0x80;
            reply->result = 8;
            reply->operation = 22;
            reply->error = 36;
            SendRadioReply(reply);
        }
        return;
    }
    event = BeginRadioReply();
    event->command = 0x80;
    event->result = RADIO_SUCCESS;
    event->operation = 16;
    event->session = info->session;
    event->state = state->status->state;
    event->size = beacon->gameInfoSize;
    /* Oversize reports still carry the length. / 超长时仍上报长度。 */
    if (event->size <= sizeof(event->gameInfo))
        CopyRadioPayload(service->dma, info, event->gameInfo, (event->size + 1) & ~1);
    SendRadioReply(event);
}

void HandleRadioEvent8B(struct DriverMessage *message)
{
    struct ConnectionResponse *reply = BeginRadioReply();
    reply->command = 12;
    reply->result = RADIO_SUCCESS;
    reply->state = 8;
    SendRadioReply(reply);
}
