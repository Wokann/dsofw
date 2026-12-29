#include "wl_service_calls.h"
#include "radio_service.h"
#include "radio_commands.h"

void DispatchRadioEvent(struct DriverMessage *message);
void IgnoreRadioEvent(struct DriverMessage *message);
void FreeRadioEvent(struct DriverMessage *message);
void HandleRadioEvent84(struct DriverMessage *message);
void HandleRadioPeerLeft(struct DriverMessage *message);
void HandleRadioPeerJoined(struct DriverMessage *message);
void HandleRadioEvent87(struct DriverMessage *message);
void HandleRadioEvent88(struct DriverMessage *message);
void HandleRadioEvent8B(struct DriverMessage *message);
void HandleRadioEvent8C(struct DriverMessage *message);
void HandleRadioEvent8D(struct DriverMessage *message);
void HandleRadioEvent180(struct DriverMessage *message);
void HandleRadioEvent182(struct DriverMessage *message);
void HandleRadioEvent184(struct DriverMessage *message);
void HandleRadioEvent185(struct DriverMessage *message);
void HandleRadioEvent186(struct DriverMessage *message);

void RunRadioCommands(void *arg)
{
    struct WirelessService *service = GetWirelessService();
    void *message;

    for (;;) {
        struct RadioPacket *packet;
        u32 command;

        RadioReceiveMessage(&service->commands, &message, MESSAGE_BLOCK);
        packet = message;
        command = packet->command;
        if (command < RADIO_COMMAND_COUNT) {
            /* A handler can change the active status block.
             * 处理函数可能更换状态块，返回后重新读取指针。 */
            service->state->status->commandBusy = 1;
            service->state->status->currentCommand = command;
            RadioCallViaR1((u32)message, (RadioCallbackEntry)RadioCommands[command]);
            service->state->status->commandBusy = 0;
        }
    }
}

void HandleRadioIgnore(struct RadioPacket *packet)
{
}

void RunRadioReplies(void *arg)
{
    struct WirelessService *service = GetWirelessService();
    void *message;
    u16 group, code;

    for (;;) {
        struct DriverMessage *reply;

        RadioReceiveMessage(&service->replies, &message, MESSAGE_BLOCK);
        reply = message;
        code = reply->operation & 0xff;
        group = reply->operation & 0xff00;
        /* Groups 0 and 1 reserve bit 7 for asynchronous events.
         * 第 0、1 组用低字节的最高位标记异步事件。 */
        if ((group == 0 || group == 0x100) && (code & 0x80)) {
            DispatchRadioEvent(reply);
        } else {
            RadioSendMessage(&service->confirmations, reply, MESSAGE_BLOCK);
        }
    }
}

void DispatchRadioEvent(struct DriverMessage *message)
{
    if (!GetWirelessService()->state)
        return;
    if (GetWirelessService()->state->status->state == 1)
        return;

    switch (message->operation) {
    case 0x84: HandleRadioEvent84(message); break;
    case 0x85: HandleRadioPeerLeft(message); break;
    case 0x86: HandleRadioPeerJoined(message); break;
    case 0x87: HandleRadioEvent87(message); break;
    case 0x88: HandleRadioEvent88(message); break;
    case 0x8b: HandleRadioEvent8B(message); break;
    case 0x8c: HandleRadioEvent8C(message); break;
    case 0x8d: HandleRadioEvent8D(message); break;
    case 0x180: HandleRadioEvent180(message); break;
    case 0x182: HandleRadioEvent182(message); break;
    case 0x184: HandleRadioEvent184(message); break;
    case 0x185: HandleRadioEvent185(message); break;
    case 0x186: HandleRadioEvent186(message); break;
    default: IgnoreRadioEvent(message); break;
    }
    /* Unrecognized events also release their buffer. / 未识别的事件也要释放缓冲区。 */
    FreeRadioEvent(message);
}
