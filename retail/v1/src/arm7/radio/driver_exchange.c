#include "wl_service_calls.h"
#include "radio_driver.h"

void ShutdownRadioSound(void);
void HaltRadioProcessor(void);

struct DriverMessage *ExchangeDriverMessage(struct DriverMessage *message)
{
    void *received;
    struct DriverMessage *response;
    struct DriverReply *result;

    RadioSendMessage(&RadioService.requests, message, MESSAGE_BLOCK);
    RadioReceiveMessage(&RadioService.confirmations, &received, MESSAGE_BLOCK);
    response = received;
    result = (struct DriverReply *)(response->data + response->words);
    /* Result 14 stops the ARM7 after notifying ARM9. / 结果为 14 时先通知 ARM9，再停机等待复位。 */
    if (result->result == 14) {
        struct RadioReply *reply = BeginRadioReply();
        reply->command = 0x80;
        reply->result = 19;
        SendRadioReply(reply);
        ShutdownRadioSound();
        HaltRadioProcessor();
    }
    return received;
}
