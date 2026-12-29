#include "wl_service_calls.h"
#include "radio_service.h"

extern struct DropRequest LinkDrop;

void HandleRadioEvent186(struct DriverMessage *message)
{
    struct WirelessState *state = GetWirelessService()->state;

    if (state->status->option4 == 1)
        return;
    /* Parent targets stations 1–14, child targets bit 0. / 父机选 1–14 号站点，子机选位 0。 */
    LinkDrop.command = 36;
    if (state->status->state == RADIO_PARENT_TRANSFER || state->status->state == RADIO_PARENT)
        LinkDrop.mask = 0x7ffe;
    else if (state->status->state == RADIO_CHILD_TRANSFER || state->status->state == RADIO_CHILD)
        LinkDrop.mask = 1;
    if (!RadioSendMessage(&GetWirelessService()->commands, &LinkDrop, 0)) {
        struct RadioReply *reply = BeginRadioReply();
        reply->command = 0x80;
        reply->result = 8;
        reply->operation = 22;
        reply->error = 36;
        SendRadioReply(reply);
    }
}

void HandleRadioEvent88(struct DriverMessage *message)
{
    struct RadioReply *reply = BeginRadioReply();
    reply->command = 0x80;
    reply->result = RADIO_SUCCESS;
    reply->operation = 17;
    SendRadioReply(reply);
}

void HandleRadioEvent87(struct DriverMessage *message)
{
    struct RadioReply *reply = BeginRadioReply();
    reply->command = 0x80;
    reply->result = RADIO_SUCCESS;
    reply->operation = 18;
    SendRadioReply(reply);
}
