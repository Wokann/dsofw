#include "radio_service.h"

u32 DisableParentSendIrq(void);
void RestoreParentSendIrq(u32 mask);
u32 DisableChildSendIrq(void);
void RestoreChildSendIrq(u32 mask);
void SendParentRadioData(u16 receivers);
void SendChildRadioData(void);

void HandleRadioTransferTick(struct RadioPacket *packet)
{
    struct RadioStatus *status = GetWirelessService()->state->status;
    u32 mask;

    status->broadcast = 1;
    if (status->state == RADIO_PARENT_TRANSFER) {
        int idle;
        int start;

        mask = DisableParentSendIrq();
        /* Start one send when the batch was idle. / 仅在原先空闲时启动首轮发送。 */
        idle = status->roundsLeft == 0;
        status->roundsLeft += status->frequency;

        if (status->roundsLeft > 256)
            status->roundsLeft = 256;
        start = idle && status->roundsLeft;
        RestoreParentSendIrq(mask);

        if (start)
            SendParentRadioData(0xffff);
        /* Poll all stations every 60 ticks. / 每 60 次调度请求一次全员轮询。 */
        if (status->useSendMask == 1) {
            status->pollCountdown--;
            if (!status->pollCountdown) {
                status->pollAll = 1;
                status->pollCountdown = 60;
            }
        }
    } else if (status->state == RADIO_CHILD_TRANSFER) {
        int send = 0;
        mask = DisableChildSendIrq();
        if (status->childSendPending == 1 && status->sending != 1) {
            send = 1;
            status->childSendPending = 0;
        }
        RestoreChildSendIrq(mask);
        if (send == 1)
            SendChildRadioData();
    }
}

void HandleRadioSendParent(struct RadioPacket *packet)
{
    if (GetWirelessService()->state->status->state == RADIO_PARENT_TRANSFER)
        SendParentRadioData(packet->arguments[0]);
}

void HandleRadioSendChild(struct RadioPacket *packet)
{
    if (GetWirelessService()->state->status->state == RADIO_CHILD_TRANSFER)
        SendChildRadioData();
}
