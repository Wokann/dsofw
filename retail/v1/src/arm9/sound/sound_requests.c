#include "sound_request.h"
#include "sound_alarm_slots.h"

enum {
    SOUND_TAG = 7,
    RECORD_COUNT = 256,
    MAX_SUBMITTED = 8
};

/* ARM9 submits a linked list. ARM7 advances the shared tag after processing it.
 * ARM9 按链表提交命令，ARM7 处理完一批后更新共享计数。 */
struct Request *RequestPendingTail;
struct Request *RequestPendingHead;
int SoundRequestsInitialized;
u32 CompletedRequestTag;
u32 PendingRequestTag;
struct Request *RequestFreeHead;
struct Request *RequestFreeTail;
int ReclaimIndex;
int SubmitIndex;
int SubmittedCount;
struct Request *SubmittedRequests[MAX_SUBMITTED + 1];

/* Both CPUs use these buffers. / 两个 CPU 共用的缓冲区按缓存行对齐。 */
struct SoundStatus SoundSharedData __attribute__((aligned(32)));
struct Request SoundRequestPool[RECORD_COUNT] __attribute__((aligned(32)));

void InitRequestPool(void);
struct Request *AcquireRequestRecord(int wait);
void EnqueueRequestRecord(struct Request *record);
void QueueRequestRecord(u32 command, u32 a, u32 b, u32 c, u32 d);
void QueueTrackParameter(u32 player, u32 tracks, u32 offset, u32 value, u32 width);
void QueuePlayerParameter(u32 player, u32 offset, u32 value, u32 width);

int SendPxiWord(u32 tag, u32 data, int error);
int IsPxiCallbackReady(u32 tag, u32 cpu);
void Arm9SetPxiReceiveCallback(u32 tag, void (*callback)(u32, u32, int));
void Arm9BusyWaitByLoop4(u32 cycles);
u32 Arm9DisableIrqReturnPriorMask(void);
u32 Arm9RestoreIrqMask(u32 mask);
int ShouldSkipSoundDriver(void);
void ReceiveSoundAlarm(u32 tag, u32 data, int error);
int CountPendingRequests(void);
int CountFreeRequests(void);
int IsRequestComplete(u32 tag);
struct Request *ReclaimRequests(int wait);
void NotifySoundDriver(void);

void CleanAndInvalidateDataCacheRange(const void *addr, u32 size);
int SubmitRequests(int wait);
int CountSubmittedRequests(void);
struct Request *PopFreeRequestRecord(void);
void InitSoundPxi(void);

void InitRequestPool(void)
{
    struct Request *record;
    int i;

    InitSoundPxi();
    RequestFreeHead = SoundRequestPool;
    for (i = 0; i < RECORD_COUNT - 1; i++)
        SoundRequestPool[i].next = &SoundRequestPool[i + 1];
    SoundRequestPool[RECORD_COUNT - 1].next = 0;
    RequestFreeTail = &SoundRequestPool[RECORD_COUNT - 1];
    RequestPendingHead = 0;
    RequestPendingTail = 0;
    SubmittedCount = 0;
    ReclaimIndex = 0;
    SubmitIndex = 0;
    PendingRequestTag = 1;
    CompletedRequestTag = 0;

    SoundShared = &SoundSharedData;
    InitSoundSharedData(SoundShared);
    record = AcquireRequestRecord(1);
    if (record) {
        record->command = 0x19;
        record->args[0] = (u32)SoundShared;
        EnqueueRequestRecord(record);
        SubmitRequests(1);
    }
}

struct Request *ReclaimRequests(int wait)
{
    struct Request *head, *tail;

    if (!wait) {
        if (CompletedRequestTag == ReadCompletionTag())
            return 0;
    } else {
        while (CompletedRequestTag == ReadCompletionTag()) {
        }
    }

    head = SubmittedRequests[ReclaimIndex];
    ReclaimIndex++;
    if (ReclaimIndex > MAX_SUBMITTED)
        ReclaimIndex = 0;
    tail = head;
    while (tail->next)
        tail = tail->next;
    if (RequestFreeTail)
        RequestFreeTail->next = head;
    else
        RequestFreeHead = head;
    RequestFreeTail = tail;
    SubmittedCount--;
    CompletedRequestTag++;
    return head;
}

struct Request *AcquireRequestRecord(int wait)
{
    struct Request *record;

    if (ShouldSkipSoundDriver())
        return 0;
    record = PopFreeRequestRecord();
    if (!record) {
        if (!wait)
            return 0;
        if (CountSubmittedRequests() > 0) {
            while (ReclaimRequests(0)) {
            }
            record = PopFreeRequestRecord();
            if (record)
                return record;
        } else {
            SubmitRequests(1);
        }
        NotifySoundDriver();
        do {
            ReclaimRequests(1);
            record = PopFreeRequestRecord();
        } while (!record);
    }
    return record;
}

void EnqueueRequestRecord(struct Request *record)
{
    if (!RequestPendingTail)
        RequestPendingTail = RequestPendingHead = record;
    else {
        RequestPendingTail->next = record;
        RequestPendingTail = record;
    }
    record->next = 0;
}

int SubmitRequests(int wait)
{
    if (!RequestPendingHead)
        return 1;
    if (SubmittedCount >= MAX_SUBMITTED) {
        if (!wait)
            return 0;
        do {
            ReclaimRequests(1);
        } while (SubmittedCount >= MAX_SUBMITTED);
    }

    CleanAndInvalidateDataCacheRange(SoundRequestPool, sizeof(SoundRequestPool));
    if (SendPxiWord(SOUND_TAG, (u32)RequestPendingHead, 0) < 0) {
        if (!wait)
            return 0;
        while (SendPxiWord(SOUND_TAG, (u32)RequestPendingHead, 0) < 0) {
        }
    }

    SubmittedRequests[SubmitIndex] = RequestPendingHead;
    SubmitIndex++;
    if (SubmitIndex > MAX_SUBMITTED)
        SubmitIndex = 0;
    RequestPendingHead = 0;
    RequestPendingTail = 0;
    SubmittedCount++;
    PendingRequestTag++;
    return 1;
}

void WaitForRequest(u32 tag)
{
    if (IsRequestComplete(tag))
        return;
    while (ReclaimRequests(0)) {
    }
    if (IsRequestComplete(tag))
        return;
    NotifySoundDriver();
    while (!IsRequestComplete(tag))
        ReclaimRequests(1);
}

u32 GetRequestTag(void)
{
    return !RequestPendingHead ? CompletedRequestTag : PendingRequestTag;
}

int IsRequestComplete(u32 tag)
{
    if (tag > CompletedRequestTag)
        return tag - CompletedRequestTag >= 0x80000000UL;
    return CompletedRequestTag - tag < 0x80000000UL;
}

int CountFreeRequests(void)
{
    struct Request *record = RequestFreeHead;
    int count = 0;

    while (record) {
        count++;
        record = record->next;
    }
    return count;
}

int CountPendingRequests(void)
{
    struct Request *record = RequestPendingHead;
    int count = 0;

    while (record) {
        count++;
        record = record->next;
    }
    return count;
}

int CountSubmittedRequests(void)
{
    int freeCount = CountFreeRequests();

    return RECORD_COUNT - freeCount - CountPendingRequests();
}

void ReceiveSoundAlarm(u32 tag, u32 data, int error)
{
    u32 mask = Arm9DisableIrqReturnPriorMask();

    DispatchSoundAlarm(data);
    Arm9RestoreIrqMask(mask);
}

void InitSoundPxi(void)
{
    Arm9SetPxiReceiveCallback(SOUND_TAG, ReceiveSoundAlarm);
    if (!ShouldSkipSoundDriver()) {
        while (!IsPxiCallbackReady(SOUND_TAG, 1))
            Arm9BusyWaitByLoop4(100);
    }
}

void NotifySoundDriver(void)
{
    while (SendPxiWord(SOUND_TAG, 0, 0) < 0) {
    }
}

struct Request *PopFreeRequestRecord(void)
{
    struct Request *record = RequestFreeHead;

    if (!record)
        return 0;
    RequestFreeHead = record->next;
    if (!RequestFreeHead)
        RequestFreeTail = 0;
    return record;
}

void QueueStartSequence(u32 player, u32 sequence, u32 offset, u32 bank)
{
    QueueRequestRecord(SND_START_SEQUENCE, player, sequence, offset, bank);
}

void QueueStopSequence(u32 player)
{
    QueueRequestRecord(SND_STOP_SEQUENCE, player, 0, 0, 0);
}

void QueuePlayerHalfword(u32 player, u32 value)
{
    QueuePlayerParameter(player, 6, value, 2);
}

void QueuePlayerByte(u32 player, u32 value)
{
    QueuePlayerParameter(player, 4, value, 1);
}

void QueueTrackHalfword(u32 player, u32 tracks, u32 value)
{
    QueueTrackParameter(player, tracks, 0x0c, value, 2);
}

void QueueTrackByte(u32 player, u32 tracks, u32 value)
{
    QueueTrackParameter(player, tracks, 0x1a, value, 1);
}

void QueueStartTimers(u32 channels, u32 capture, u32 alarms, u32 flags)
{
    QueueRequestRecord(SND_START_TIMERS, channels, capture, alarms, flags);
}

void QueueStopTimers(u32 channels, u32 capture, u32 alarms, u32 flags)
{
    int index;
    u32 mask = alarms;

    for (index = 0; index < ALARM_COUNT && mask; index++, mask >>= 1) {
        if (mask & 1)
            InvalidateAlarmHandler(index);
    }
    QueueRequestRecord(SND_STOP_TIMERS, channels, capture, alarms, flags);
}

void QueueSoundCapture(u32 unit, u32 format, u32 dst, u32 length,
                       u32 repeat, u32 input, u32 output)
{
    u32 flags = (unit << 31) | (format << 30) | (repeat << 29)
              | (input << 28) | (output << 27);

    QueueRequestRecord(SND_CONFIGURE_CAPTURE, dst, length, flags, 0);
}

void QueueSoundAlarm(u32 index, u32 delay, u32 period, AlarmHandler handler, void *arg)
{
    u32 generation = InstallAlarmHandler(index, handler, arg);

    QueueRequestRecord(SND_CONFIGURE_ALARM, index, delay, period, generation);
}

void QueueLockChannels(u32 channels, u32 flags)
{
    QueueRequestRecord(SND_LOCK_CHANNELS, channels, flags, 0, 0);
}

void QueueUnlockChannels(u32 channels, u32 flags)
{
    QueueRequestRecord(SND_UNLOCK_CHANNELS, channels, flags, 0, 0);
}

void QueueChannelVolume(u32 channels, u32 volume, u32 shift)
{
    QueueRequestRecord(SND_SET_CHANNEL_VOLUMES, channels, volume, shift, 0);
}

void QueuePcmChannel(u32 channel, u32 format, u32 source, u32 repeat,
                     u32 loopStart, u32 length, u32 volume, u32 shift,
                     u32 timer, u32 pan)
{
    QueueRequestRecord(SND_CONFIGURE_PCM_CHANNEL, (timer << 16) | channel, source,
                       length | ((volume << 24) | (shift << 22)),
                       loopStart | ((pan << 16) | ((repeat << 26) | (format << 24))));
}

void QueueSoundOutput(u32 left, u32 right, u32 channel1, u32 channel3)
{
    QueueRequestRecord(SND_SET_OUTPUT, left, right, channel1, channel3);
}

void QueuePlayerParameter(u32 player, u32 offset, u32 value, u32 width)
{
    QueueRequestRecord(SND_SET_PLAYER_PARAMETER, player, offset, value, width);
}

void QueueTrackParameter(u32 player, u32 tracks, u32 offset, u32 value, u32 width)
{
    QueueRequestRecord(SND_SET_TRACK_PARAMETER, (width << 24) | player, tracks, offset, value);
}

void QueuePanAttenuation(u32 level)
{
    QueueRequestRecord(SND_SET_PAN_ATTENUATION, level, 0, 0, 0);
}

void QueueRequestRecord(u32 command, u32 a, u32 b, u32 c, u32 d)
{
    struct Request *record = AcquireRequestRecord(1);

    if (record) {
        record->command = command;
        record->args[0] = a;
        record->args[1] = b;
        record->args[2] = c;
        record->args[3] = d;
        EnqueueRequestRecord(record);
    }
}

void InitSoundRequests(void)
{
    if (!SoundRequestsInitialized) {
        SoundRequestsInitialized = 1;
        InitRequestPool();
        ClearAlarmHandlers();
    }
}
