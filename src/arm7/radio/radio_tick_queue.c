#include "wl_service_calls.h"
#include "radio_service.h"

extern u32 RadioTickCommand;
void QueueRadioTick(void);

void FinishParentScanline(void)
{
    struct WirelessState *state = GetWirelessService()->state;

    if (state->status->transferring == 1) {
        ScheduleRadioLine(&state->scanline, 211);
        QueueRadioTick();
    }
}

void QueueRadioTick(void)
{
    struct WirelessService *service = GetWirelessService();
    RadioTickCommand = 28;

#if FW_REGION == INTL && FW_INTL_VERSION < 3
    if (!RadioSendMessage(&service->commands, &RadioTickCommand, 0) && service->state) {
        struct RadioReply *reply = BeginRadioReply();
        reply->command = 0x80;
        reply->result = 8;
        reply->operation = 22;
        reply->error = 28;
        SendRadioReply(reply);
    }
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    RadioSendMessage(&service->commands, &RadioTickCommand, 0);
#endif
}

void RadioScanlineHook(void)
{
}
