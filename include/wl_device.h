#ifndef WL_DEVICE_H
#define WL_DEVICE_H

#include "arm7/wl_peer.h"
#include "wl_command.h"
#include "radio_startup.h"
#include "wl_flash.h"

enum { WL_OFF = 0, WL_IDLE = 0x10, WL_TEST_SIGNAL = 0x11, WL_TEST_FRAMES = 0x12, WL_READY = 0x20, WL_AUTHENTICATED = 0x30, WL_ACTIVE = 0x40 };

struct WlQueue {
    struct DriverMessage *first, *last;
    u16 count, id;
};

enum {
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    WL_TASK_COUNT = 22,
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    WL_TASK_COUNT = 24,
#endif
    WL_NO_TASK = 0xffff,
    WL_TASK_IRQ = 0x01000010,
    WL_QUEUE_IRQ = 0x01000000,
    WL_BEACON_SENT = 8,
    WL_AGE_PEERS = 10,
    WL_DISPATCH = 11,
    WL_RECEIVE = 12,
    WL_TX_COMPLETE = 14,
    WL_FLUSH = 19
};

enum {
    WL_TX_SUCCESS = 0,
    WL_TX_FAILURE = 1,
    WL_TX_RETRIES = 2,
    WL_TX_UNICAST_COUNT = 4,
    WL_TX_GROUP_COUNT = 5,
    WL_TX_PROTECTED_COUNT = 6,
    WL_TX_BEACON_COUNT = 7,
    WL_RX_FRAGMENT_COUNT = 9,
    WL_RX_UNICAST_COUNT = 10,
    WL_RX_GROUP_COUNT = 11,
    WL_RX_BEACON_COUNT = 13,
    WL_RX_DUPLICATE_COUNT = 15,
    WL_DUPLICATE_POLLS = 16,
    WL_REPLY_RETRIES = 26,
    WL_REPLY_COUNT = 27
};

struct WlTaskEntry {
    u16 next, queued;
    WlTask *handler;
};

struct WlScheduler {
    u16 head[4], tail[4];
    u16 priority, runningPriority, runningTask;
    u16 field016;
    struct Thread thread;
    struct WlTaskEntry tasks[WL_TASK_COUNT];
};

struct WlBuffers {
    struct WlAllocator allocator;
    struct WlQueue events;
    /* IDs 3–5 are TX channels 0–2. / 3–5 号队列对应发送通道 0–2。 */
    struct WlQueue queues[8];
    struct WlQueue replies, requests;
};

/* The second argument of a queued completion controls whether it may start the next frame.
 * 队列帧完成时，第二个参数非零才允许继续发送下一帧。 */
enum WlTxCompletion {
    WL_TX_NO_RESUME = 0,
    WL_TX_EXPIRED_AFTER_RETRY_CHECK = 1,
    WL_TX_SOURCE_COMPLETE = 2,
    WL_TX_DIRECT_COMPLETE = 3
};

struct WlTxSlot {
    u16 active;
    u16 starts, completions, field06;
    volatile u16 *frame;
    struct WlTxFrame *source;
    RadioCallbackEntry complete;
};

struct WlPeer {
    u16 state, associationId;
    u16 address[3];
    u16 rxSignal;
    u16 capability, challengeSeed, supportedRates, txRate;
    u16 lastSequence;
    u16 queued, lifetime, lifetimeLimit;
};

struct WlTxHeader {
    u16 field00, peer, queuedAt, bodyLength, status;
    u16 field0A, retries, requestedRate, rate;
    u16 length, control, duration, destination[3];
    u16 addr2[3], addr3[3], sequence;
};

enum WlAuthState {
    WL_AUTH_START = 0x30,
    WL_AUTH_WAIT_SECOND = 0x31,
    WL_AUTH_WAIT_FOURTH = 0x33,
    WL_AUTH_FINISH = 0x35
};

/* Only shared-key frames with a challenge include the last two fields and payload.
 * 只有携带质询文本的帧才带有元素编号、长度与后续数据。 */
struct WlAuthBody {
    u16 algorithm, sequence, status;
    u8 elementId, length;
    u16 challenge[];
};

struct WlTxFrame {
    struct WlTxHeader header;
    union {
        u16 firstWord;
        u16 reason;
        struct { u16 capability, interval; } request;
        struct { u16 timestamp[4], interval, capability; } probe;
        struct WlAuthBody auth;
        struct { u16 capability, status, id; } association;
        const u16 *external;
    } body;
};

union WlSequence {
    u16 value;
    struct {
        u16 fragment : 4;
        u16 sequence : 12;
    } bits;
};

struct WlFragmentKey {
    u16 destination[3], source[3];
    union WlSequence control;
    u16 reserved;
};

struct WlReassembly {
    u16 remaining, fragmentSize;
    struct WlFragmentKey key;
    struct DriverMessage *message;
};

struct WlPollResult {
    struct DriverMessage message;
    struct ParentBatch batch;
};

struct WlTransmit {
    struct WlTxSlot slots[7];
    u32 flags;
    struct WlPollResult *reply;
    u16 pollReplyTime, pollDeadline, replyMask, receivedMask, pollLength, retryLimit;
    u16 lastTxMask;
    u16 associationMask;
    u16 field488, pendingReply, field48C, retryStops;
    u16 slot3Restarts, pendingSlot3Ends;
    u16 expiredFrames, cursorResets;
};

struct WlBeaconEntry {
    u16 signal, channel, capability;
    u16 bssid[3];
    u16 ssidLength;
    u8 ssid[32];
    u16 interval, lifetime;
};

struct WlConfig {
    u16 crc, length;
    u8 data[];
};

enum {
    WL_SCAN_START = 0x10,
    WL_SCAN_NEXT = 0x11,
    WL_SCAN_LISTEN = 0x12,
    WL_SCAN_WAIT = 0x13,
    WL_SCAN_FINISH = 0x15
};

struct WlScanWork {
    u16 state, field02, remainingWords;
    u16 channelIndex, field08, elapsed, interval;
    u8 unknown0E[10];
    struct DriverScanRequest *request;
    struct DriverScanReply *reply;
};

struct WlMeasureWork {
    u16 state, field02;
    u32 samples, busy;
    u16 powerForce, baseband13, baseband35, field12;
    u16 channelIndex, result;
    struct DriverMeasureRequest *request;
    struct DriverMeasureReply *reply;
};

enum {
    WL_MEASURE_START = 0x80,
    WL_MEASURE_NEXT,
    WL_MEASURE_SAMPLE,
    WL_MEASURE_REPORT,
    WL_MEASURE_FINISH
};

struct WlMlmeWork {
    u16 state, field02, result, status;
    u8 unknown08[16];
    struct DriverMessage *request;
    struct DriverReply *reply;
};

struct WlRateSet {
    u16 basic, supported;
};

struct WlLink {
    u8 unknown308[8];
    u16 state, field312, mode;

#if FW_REGION == INTL && FW_INTL_VERSION < 3
    u16 powerSave : 1;
    u16 powerStateBit1 : 1;
    u16 busy : 1;
    u16 powerOption : 1;
    u16 testRate : 1;
    u16 repeatTest : 1;
    u16 syncBeacon : 1;
    u16 otherFlags : 9;
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    u16 powerSave, powerStateBit1, busy, powerOption;
    u16 testRate, repeatTest, syncBeacon;
#endif

    u16 field318, ssidLength;
    u8 ssid[32], ssidMask[32];
    struct WlRateSet rates;
    u16 bssid[3];
    u16 associationId;
    u16 field368, beaconInterval;
    u16 listenInterval, listenIntervalCopy;
    u16 dtimPeriod, dtimCount, defaultTxRate;
    u16 channel, capability;
    u16 beaconLossLimit, missedBeacons;
    u16 parentAddress[3];
    u16 parentPeer, frameControl, lifetimeLimit, pendingTraffic;
    u16 field38C, ssidOffset;
    u16 timOffset;
    u16 vendorOffset, field394;
    u16 rxRingBytes;
    u8 *gameInfo;
    u16 gameInfoSize, gameInfoFlags, gameInfoChanged;
    u16 txPowerDownRequested;
    u32 maintenanceTicks;
    u16 savedBaseband6, field3AA;
    u16 errorFlags;
    u16 field3AE, rxErrors;
    u16 damagedSlots, rebuiltFrames;
    u16 frameResets, slot3Timeouts, replyRestarts;
};

struct WlSettings {
    struct WlPeer *peers;
    u16 peerCapacity, peerLimit;
    u16 address[3], retryLimit;
    u16 enabledChannels, configuredMode;
    u16 rateMode, authMode;
    u16 privacyMode, keyIndex, lifetimeFactor;
    u16 omitBeaconSsid : 1;
    u16 requireProbeSsid : 1;
    u16 shortPreamble : 1;
    u16 option3 : 1;
    u16 option4 : 1;
    u16 option5 : 1;
    u16 reportBeacons : 1;
    u16 options2FE : 9;
    u16 postBeacon;
    u16 initErrors;
    u32 configuredFields;
};

struct WlCommandState {
    struct DriverMessage *current;
    u16 pending;
    u16 field3E2;
};

struct WlRadio {
    struct RadioParams params;
    u16 bbChannelRows, reserved;
    u32 powerBase;
};

struct WlRandomState {
    u16 multiplier, increment, seed;
};

struct WlRxState {
    u16 lastPollSequence;
    u16 deferredResets, rxEnd, pollFlags;
};

#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    struct WlPeerState {
        u16 peerCount;
        u16 powerSavePeers, txAllowedPeers, inactivePeers;
        u16 associationCount, associationMask;
    };
#endif

struct WlDevice {
    struct WlScheduler scheduler;
    struct WlBuffers buffers;
    u8 buffersReserved[0x30];
    struct WlBeaconEntry beacons[4];
    struct MessageQueue *replyQueue;
    struct MessageQueue *requestQueue;
    u32 dmaChannel, dmaLimit;
    u32 spiLock;
    struct WlConfig *config;
    struct WlSettings settings;
    struct WlLink link;
    union {
        struct WlMlmeWork mlme;
        struct WlScanWork scan;
        struct WlMeasureWork measure;
    } management;
    struct WlCommandState command;
    struct WlTransmit tx;
    struct WlRxState rx;
    struct WlReassembly fragments[3];

#if FW_REGION == INTL && FW_INTL_VERSION < 3
    u16 peerCount;
    u16 powerSavePeers, txAllowedPeers, inactivePeers;
    u16 associationCount, associationMask;
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    union {
        struct WlPeerState peerState;
        struct {
            u16 peerCount;
            u16 powerSavePeers, txAllowedPeers, inactivePeers;
            u16 associationCount, associationMask;
        };
    };
#endif

    /* Same order as the 0x307 reply. / 顺序与 0x307 回复一致。 */
    u32 counters[45];
    struct WlRandomState random;
    u16 field5AE;
    struct WlRadio radio;
    struct TimerAlarm periodicAlarm;
    struct TimerAlarm timeout;
    u32 field618;
    u16 rxOptions, flashChannels;
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    u8 unknown620[0x64c - 0x620];
    struct WlTxHeader txTemplate;
#endif
};

#define WL_DEVICE (*(struct WlDevice **)0x0380fff4)

/* Keep the slot stride across callbacks and reload the device for each field.
 * 回调前先算好槽偏移，访问各字段时重新读取设备指针。 */
#define WL_TX_FIELD(type, base, offset, member) \
    (*(type *)((u8 *)WL_DEVICE + (offset) + (u32)&((struct WlDevice *)0)->tx.slots[base].member))

u32 DisableWlIrqs(u32 mask);
u32 EnableWlIrqs(u32 mask);
void ScheduleWlTask(int priority, u16 task);
void QueueWlRequest(struct DriverMessage **message);
u16 PopWlTask(u16 priority);
int QueueNewWlMessage(struct WlQueue *queue, struct DriverMessage *message);

#define NO_MESSAGE ((struct DriverMessage *)-1)
enum { WL_MESSAGE_TAG = 0xbf1d };

struct WlTxFrame *BuildWlAuthentication(const u16 *address, u16 challengeLength);
void InitWlLink(struct WlPeer *peers, unsigned count);
void InitWlScheduler(void);
void ResetWlPending(void);
void InitWlManagement(void);
void InitWlPeerTable(void);
void PowerDownWlRadio(void);
void InitWlRegisters(void);
void InitWlDefaults(void);

int CheckWlConfig(u32 *report);
void InitWlQueue(struct WlQueue *queue, u16 id);
struct DriverMessage *NextWlMessage(struct DriverMessage *message);
int AppendWlMessage(struct WlQueue *queue, struct DriverMessage *message);
int RemoveWlMessage(struct WlQueue *queue, struct DriverMessage *message);
int MoveWlMessage(struct WlQueue *src, struct WlQueue *dst, struct DriverMessage *message);

int FreeWlMessage(struct WlQueue *queue, struct DriverMessage *message);
struct DriverMessage *AllocWlMessage(struct WlQueue *queue, u32 size);
void SendWlReply(struct WlQueue *queue, struct DriverMessage *message);
void FlagWlError(u16 flags);

#if FW_REGION == INTL && FW_INTL_VERSION < 3
    #define WlChannelEnabled(ch) ((1 << (ch)) & WL_DEVICE->settings.enabledChannels)
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    unsigned WlChannelEnabled(unsigned channel);
    int WlAddressesEqual(const u16 *a, const u16 *b);
#endif

unsigned FindWlPeer(const u16 *address);
unsigned GetOrCreateWlPeer(const u16 *address);
void IncrementWlPeerQueue(struct WlTxFrame *frame);
void DecrementWlPeerQueue(struct WlTxFrame *frame);
void FinishWlTx(struct WlQueue *queue, struct DriverMessage *message);
void CancelWlTxQueue(unsigned channel, int reply);
void CancelWlPeerTx(unsigned peer);

void SetWlPeerPowerSave(unsigned index, unsigned enabled);
void SetWlPeerSignal(unsigned index, u16 signal);
void QueueWlGroupFrame(struct WlQueue *queue, struct DriverMessage *message);
void StartWlGroupTx(void);
void QueueWlManagementFrame(struct WlTxFrame *frame);

#endif
