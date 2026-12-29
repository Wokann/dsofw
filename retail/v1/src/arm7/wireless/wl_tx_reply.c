#include "wl_device.h"

void ResetWlTxSlots45(void);
void ResetWlTxSlot3(void);
void ResetWlDataTx(void);

int WlCommand104(struct DriverMessage *request, struct DriverReply *reply)
{
    reply->words = 1;
    if (request->data[0] & 1)
        ResetWlTxSlots45();
    if (request->data[0] & 2)
        ResetWlTxSlot3();
    if (request->data[0] & 4)
        ResetWlDataTx();
    return 0;
}

void FinishWlTx(struct WlQueue *queue, struct DriverMessage *message)
{
    struct DriverReply *reply = (struct DriverReply *)((u8 *)message
                              + message->words * 2 + sizeof(*message));
    struct WlTxFrame *frame = (struct WlTxFrame *)message->data;

    message->operation = reply->operation;
    reply->words = 2;
    reply->result = 0;
    reply->data[0] = frame->header.status;
    SendWlReply(queue, message);
}
