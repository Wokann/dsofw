#include "radio_service.h"

void FillRadioTransferArea(u16 value, void *dst, u32 size);
void CreateRadioAlarm(struct TimerAlarm *alarm);
void RadioInitMutex(struct Mutex *mutex);
void InitRadioScanlineAlarm(void);

void InitRadioTransferState(void)
{
    struct WirelessState *state = GetWirelessService()->state;
    volatile u16 first;

    state->status->transferring = 0;
    state->status->field18 = 0;
    state->status->field14 = 0;
    state->status->useSendMask = 0;
    state->status->singlePacket = 0;
    state->status->option3 = 0;
    state->status->sendSize = 0;
    state->status->receiveSize = 0;

    /* V1 fills the 0x100-byte sequence table and the first 0x100 bytes of the send slots.
     * 原代码还会写到发送槽的前 0x100 字节，InitSendQueue 随后单独初始化槽位。 */
    first = 1;
    FillRadioTransferArea(first, state->status->sequences, 0x200);
    CreateRadioAlarm(&state->status->transferAlarm);
    RadioInitMutex(&state->status->sendLock);
    InitRadioScanlineAlarm();
}
