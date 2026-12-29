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
    #if FW_REGION == INTL && FW_INTL_VERSION < 3
        idle = status->roundsLeft == 0;
        status->roundsLeft += status->frequency;
    #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
        idle = ((volatile struct RadioStatus *)status)->roundsLeft == 0;
        status->roundsLeft = status->roundsLeft + status->frequency;
    #endif

        if (status->roundsLeft > 256)
            status->roundsLeft = 256;
        start = idle && status->roundsLeft;
        RestoreParentSendIrq(mask);

        if (start)
            SendParentRadioData(0xffff);
        /* Poll all stations every 60 ticks. / 每 60 次调度请求一次全员轮询。 */
        if (status->useSendMask == 1) {
        #if FW_REGION == INTL && FW_INTL_VERSION < 3
            status->pollCountdown--;
        #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
            status->pollCountdown = status->pollCountdown - 1;
        #endif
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

#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
void RetryParentFrame(u16 receivers);

/* Event 0x184 queues command 39 with the previous receiver mask.
 * 事件 0x184 在异常分支中将接收方掩码交给命令 39。 */
void HandleRadioRetryParent(struct RadioPacket *packet)
{
    if (GetWirelessService()->state->status->state == RADIO_PARENT_TRANSFER)
        RetryParentFrame(packet->arguments[0]);
}
#endif
