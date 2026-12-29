#ifndef RADIO_FRAME_H
#define RADIO_FRAME_H

#include "radio_service.h"

struct RadioFrame {
    u16 reserved[3], size, flags, deadline, timestamp;
    union {
        u16 value;
        struct { u8 unknown0E, signal; } bytes;
    } quality;
    /* Event 0x182 retains the receive length, signal and MAC header.
     * 事件 0x182 保留接收长度、信号值和 MAC 帧头。 */
    u16 rxLength, rxSignal, control, duration;
    u16 destination[3], source[3];
    u16 addr3[3], sequenceControl, replyTime, mask, header;
    u8 payload[];
};

struct FrameReply {
    u16 command, result, operation, reserved;
    void *frame;
    u16 timestamp, quality, destination[3], source[3];
    u16 sequenceControl, replyTime, mask;
};

u8 DecodeRadioSignal(u8 sample);
int FinishRadioSend(int failed, u16 failedMask);
void WaitForRadioReply(void);
void ReceiveRadioFrame(u16 player, u16 firstHeader, unsigned char *data, int remaining, void *receive);
void CancelRadioAckAlarm(struct TimerAlarm *alarm);

static inline u16 RecordRadioSignal(struct DriverMessage *message)
{
    struct WirelessService *service = GetWirelessService();
    struct RadioFrame *frame = (void *)message->data;

#if FW_REGION == INTL && FW_INTL_VERSION < 3
    service->signalHistory[service->signalIndex] = DecodeRadioSignal(frame->quality.bytes.signal);
    service->signalIndex = (service->signalIndex + 1) & 15;
    return RadioSignalLevel(service->signalHistory, 16);
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    (void)service;
    PushRadioSignal(DecodeRadioSignal(frame->quality.bytes.signal));
    return AverageRadioSignalLevel();
#endif
}

#endif
