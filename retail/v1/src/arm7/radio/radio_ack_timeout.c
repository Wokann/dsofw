#include "wl_service_calls.h"
#include "radio_service.h"

void *AllocateRadioEvent(int arena, int heap, u32 size);

void PostRadioAckTimeout(void *arg)
{
    struct WirelessService *service = GetWirelessService();
    struct DriverMessage *message = AllocateRadioEvent(service->arena, service->heap, 64);
    /* Route timeouts through the same queue as hardware ACKs. / 超时与硬件确认共用回复队列。 */
    message->operation = 0x185;
    message->words = 0;
    if (!RadioSendMessage(&service->replies, message, 0) && service->state) {
        struct RadioReply *reply = BeginRadioReply();
        reply->command = 0x80;
        reply->result = 8;
        reply->operation = 22;
        reply->error = 0x80;
        SendRadioReply(reply);
    }
}
