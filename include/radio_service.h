#ifndef RADIO_SERVICE_H
#define RADIO_SERVICE_H

#include "radio_work.h"
#include "radio_scan.h"
#include "message_queue.h"
#include "scanline_alarm.h"

enum RadioState {
    RADIO_PARENT = 7,
    RADIO_CHILD = 8,
    RADIO_PARENT_TRANSFER = 9,
    RADIO_CHILD_TRANSFER = 10
};

enum RadioResult { RADIO_SUCCESS, RADIO_FAILURE, RADIO_QUEUED };

struct WirelessState {
    struct RadioStatus *status;
    u32 unknown04;
    void *response;
    u32 unknown0C;
    struct ScanDescriptor host;
    struct ScanlineAlarm scanline;
};

struct WirelessService {
    struct MessageQueue requests;
    void *requestBuffer[2];
    struct MessageQueue replies;
    void *replyBuffer[4];
    struct MessageQueue confirmations;
    void *confirmationBuffer[4];
    struct MessageQueue commands;
    void *commandBuffer[32];
    /* Both stacks grow down. / 两个线程栈都向低地址增长。 */
    u8 commandStack[0x1000];
    u8 replyStack[0x400];
    struct Mutex replyMutex;
    u32 dma;
    int arena, heap;
    struct WirelessState *state;
    u8 signalHistory[16];
    u32 signalIndex;
};

struct DropRequest {
    u32 command, mask;
};

struct RadioReply {
    u16 command, result, operation, error;
    u16 values[2];
};

struct DriverMessage {
    /* The driver links the six cleared halfwords into a queue.
     * 驱动利用请求开头预留的六个半字维护双向链表。 */
    union {
        u16 words[6];
        struct {
            struct DriverMessage *prev, *next;
            u16 queue, tag;
        } link;
    } header;
    u16 operation, words;
    u16 data[];
};

/* The driver and the radio service exchange these records in event 0x184.
 * 驱动通过事件 0x184 将每个子机的应答交给无线服务。 */
struct ChildFrame {
    u16 size;
    union {
        u16 value;
        struct { u8 info, signal; } bytes;
    } quality;
    u16 player, retries, header;
    u8 payload[];
};

struct ParentBatch {
    u16 failed, disconnected, count, stride, retries;
    u8 frames[];
};

struct WlPollRequest {
    struct DriverMessage message;
    u16 flags, retryLimit;
    u16 replyTime, peers;
    u16 deadline, startTime;
    u16 length, header;
    const u16 *data;
};

struct WlReplyRequest {
    struct DriverMessage message;
    u16 length, header;
    const u16 *data;
};

struct DriverSettings {
    /* The header precedes 72 halfwords of parameters for command 0x200.
     * 命令 0x200 的头后是 72 个半字的参数。 */
    struct DriverMessage message;
    u16 address[3], retryLimit, enabledChannels, reserved;
    u16 mode, rateMode, privacyMode, keyIndex;
    u16 keys[4][10];
    u16 omitBeaconSsid, requireProbeSsid, beaconLossLimit, postBeacon;
    u16 ssidMask[16], shortPreamble, authenticationMode;
};

struct DriverBeaconEvent {
    struct DriverMessage message;
    u16 field10[3], gameInfoSize, field18[3];
    u8 info, signal;
    u16 field20[7], address[3], field34[4];
    u8 gameInfo[];
};

struct DriverAssociationEvent {
    struct DriverMessage message;
    u16 address[3], associationId, ssidLength;
    u8 ssid[32];
};

struct DriverStartRequest {
    struct DriverMessage message;
    u16 ssidLength, ssid[16], beaconInterval, dtimPeriod, channel;
    u16 basicRates, supportedRates, gameInfoSize, gameInfo[];
};

struct DriverMeasureRequest {
    struct DriverMessage message;
    u16 reserved, mode, threshold, duration;
    u8 channels[16];
};

struct DriverMeasureReply {
    u16 operation, words, result, reserved;
    u16 channels[16];
};

struct DriverScanParams {
    u16 bssid[3], ssidLength, ssid[16], passive;
    u8 channels[16];
    u16 period, knownCount;
    u16 knownBssid[][3];
};

struct DriverScanRequest {
    struct DriverMessage message;
    struct DriverScanParams params;
};

struct DriverScanReply {
    u16 operation, words, result, knownMask, count;
    struct ScanHeader header;
    u16 gameInfo[64];
};

struct DriverReply {
    u16 operation, words, result;
    u16 data[];
};

extern struct WirelessService RadioService;

/* Shared ARM/Thumb bridge for callbacks taking one word in r0.
 * 通过同一跳板调用以 r0 传入一个参数的 ARM 或 Thumb 回调。 */
typedef void (*RadioCallbackEntry)(void);
u32 RadioCallViaR1(u32 arg, RadioCallbackEntry callback);
u32 RadioCallViaR2(u32 arg0, u32 arg1, RadioCallbackEntry callback);

void QueueRadioCommand(u32 tag, u32 word, int error);
struct WirelessService *GetWirelessService(void);
int RadioSendMessage(struct MessageQueue *queue, void *message, int flags);
int RadioReceiveMessage(struct MessageQueue *queue, void **message, int flags);
void *BeginRadioReply(void);
void SendRadioReply(void *reply);
int DisconnectRadioPeers(struct RadioPacket *packet, int automatic);
void SwapRadioAddress(u16 *dst, const u16 *src);
struct DriverReply *StartDriverNetwork(u16 *work, u16 length, const u16 *ssid, u16 period,
                                      u16 dtimPeriod, u16 channel, u16 basic, u16 supported,
                                      u16 size, void *info);
struct DriverReply *AssociateWithStation(u16 *work, const u16 *address, u16 listenInterval, u16 timeout);
void ReportRadioError(int command, u16 operation, u16 error);
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    u16 RadioSignalLevel(const u8 *samples, u32 count);
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    u8 DecodeRadioSignal(u8 sample);
    u16 ClassifyRadioSignal(u32 sample);
    void InitRadioSignalHistory(u8 sample);
    void PushRadioSignal(u8 sample);
    u16 AverageRadioSignalLevel(void);
#endif
struct DriverReply *DisconnectStation(u16 *work, const u16 *address, u16 reason);
struct DriverReply *DriverCommand00(u16 *work, u16 value);
struct DriverReply *SendParentFrame(u32 *work, u16 mode, u16 retryLimit, u16 receiveSize,
                                    u16 receivers, u16 deadline, u16 timestamp,
                                    u16 length, u16 header, void *data);
struct DriverReply *SendChildFrame(u32 *work, u16 length, u16 header, void *data);
void InitRadioTransferState(void);
void RadioSetLedPattern(int pattern);
int StartRadioHardware(u16 *operation, u16 *error);
void InitSendQueue(void);
void LockRadioQueue(struct Mutex *lock);
void UnlockRadioQueue(struct Mutex *lock);
void ScheduleRadioTransfer(void);
void OnRadioScanline(void *arg);
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    void SetRadioScanline(struct ScanlineAlarm *alarm, int line, ScanlineHandler handler, void *arg);
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    void SetRadioScanline(struct ScanlineAlarm *alarm, int line, int delay, ScanlineHandler handler, void *arg);
#endif

static inline void ScheduleRadioLine(struct ScanlineAlarm *alarm, int line)
{
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    SetRadioScanline(alarm, line, OnRadioScanline, (void *)line);
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    SetRadioScanline(alarm, line, 10, OnRadioScanline, (void *)line);
#endif
}
int QueueRadioSend(u16 priority, u16 port, u16 receivers, void *data, u16 size,
                   RadioCallback callback, void *arg);
void BuildRadioGameInfo(void *buffer, const struct RadioConfig *config);
struct DriverReply *SetDriverGameInfo(u16 *work, u16 size, void *data);
struct DriverReply *SetRadioBeaconReporting(u16 *work, u16 value);
struct DriverReply *SetRadioPeerLifetime(u16 *work, u16 peer, u16 lifetime, u16 factor);
struct DriverReply *DriverCommand281(u16 *work);
struct DriverReply *DriverCommand283(u16 *work);
struct DriverReply *DriverCommand304(u16 *work);
struct DriverReply *QueryRadioVersion(u16 *work);
struct DriverReply *DriverCommand284(u16 *work);
struct DriverReply *DriverCommand301(u16 *work);
struct DriverReply *DriverCommand309(u16 *work, u16 a, u16 b, u16 c, u16 d);
struct DriverReply *SetRadioPeerLimit(u16 *work, u16 value);
void CopyRadioPayload(u32 dma, const void *src, void *dst, u32 size);
struct DriverReply *DriverCommand308(u16 *work);
struct DriverReply *DriverCommand303(u16 *work);
struct DriverReply *DriverCommand302(u16 *work);
struct DriverReply *DriverCommand01(u16 *work, u16 a, u16 b, u16 c);
struct DriverReply *DriverCommand0A(u16 *work, u16 a, u16 b, u16 c, void *data);
struct DriverReply *ConfigureRadioDriver(u16 *work);
int PrepareRadioDriver(int command, u16 *work);
void FillRadioBytes(void *dst, int value, u32 size);

#endif
