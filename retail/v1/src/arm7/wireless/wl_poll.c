#include "wl_service_calls.h"
#include "wl_frame.h"

#define WL_CMD_BUFFER WL_REGISTER(0x090)
#define WL_CMD_TOTAL_TIME WL_REGISTER(0x0c0)
#define WL_CMD_REPLY_TIME WL_REGISTER(0x0c4)

extern const u16 WlMulticastAddress00[3];
void CopyWlAddressTriple(u16 *dst, const u16 *first, const u16 *second, const u16 *third);
void WriteWlTxData(volatile u16 *dst, const u16 *src, u32 bytes);
unsigned DivideWlCommandTime(unsigned value, unsigned unit);
u32 LockWlCommand(void);
void UnlockWlCommand(u32 prior);
u32 LockWlScheduledCommand(void);
unsigned DivideWlElapsedTime(unsigned value, unsigned unit);
void UnlockWlScheduledCommand(u32 prior);
void UnlockWlLateCommand(u32 prior);

int WlCommand102(struct DriverMessage *request, struct DriverReply *reply)
{
    struct WlPollRequest *poll = (struct WlPollRequest *)request;

#if FW_REGION == INTL && FW_INTL_VERSION < 3
    struct WlTransmit *tx = &WL_DEVICE->tx;
#define pollLink (&WL_DEVICE->link)
#define pollConfig (&WL_DEVICE->settings)
#define pollBuffers (&WL_DEVICE->buffers)
#define pollOptions (WL_DEVICE->rxOptions)
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    struct WlLink *pollLink = &WL_DEVICE->link;
    struct WlSettings *pollConfig = &WL_DEVICE->settings;
    struct WlBuffers *pollBuffers = &WL_DEVICE->buffers;
    struct WlTransmit *tx = &WL_DEVICE->tx;
    unsigned pollOptions = WL_DEVICE->rxOptions;
#endif
    volatile u16 *frame;
    unsigned stride, sequence, count;
    unsigned copy = 1;
    unsigned bytes;
    u16 mask;
    u8 *entry;
    unsigned peer;
    unsigned start;

    reply->words = 1;
    if (pollConfig->configuredMode != 1)
        return 11;
    if (tx->slots[3].active)
        return 8;
    frame = tx->slots[3].frame;
    /* On repeat, a clear field bit reuses the previous poll parameter.
     * 重发时，未置位的参数沿用上一次的值。 */
    if (poll->flags & 0x8000) {
        if (!(poll->flags & 2))
            poll->replyTime = tx->pollReplyTime;
        if (!(poll->flags & 4))
            poll->peers = tx->lastTxMask;
        if (!(poll->flags & 8))
            poll->deadline = tx->pollDeadline;
        if (!(poll->flags & 16)) {
            poll->length = tx->pollLength;
            copy = 0;
        }
    }
    if (poll->length > WL_POLL_MAX_DATA)
        return 5;

    for (mask = 2, count = 0; mask; mask <<= 1) {
        if (poll->peers & mask)
            count++;
    }
    tx->pollReplyTime = poll->replyTime;
    /* Bit 15 selects a time interval instead of a reply size in bytes.
     * 最高位置位时，参数给出应答时间，否则给出应答字节数。 */
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    stride = poll->replyTime;
    if (stride & 0x8000) {
        poll->replyTime &= 0x7fff;
        stride = ((unsigned)poll->replyTime - 208) / 4;
        frame[7] = 234;
        if (stride > 0x10000)
            return 5;
    } else {
        if (WL_DEVICE->rxOptions & 2) {
            stride++;
            if (stride > 515)
                return 5;
            poll->replyTime = stride * 4 + 210;
            frame[7] = 240;
        } else {
            if (stride > 514)
                return 5;
            poll->replyTime = stride * 4 + 208;
            frame[7] = 234;
        }
    }
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    if (poll->replyTime & 0x8000) {
        poll->replyTime = poll->replyTime & 0x7fff;
        stride = ((unsigned)poll->replyTime - 208) / 4;
        frame[7] = 234;
        if (stride > 0x10000)
            return 5;
    } else {
        unsigned extraBytes, extraTime, extraDuration;
        if (pollOptions & 2) {
            extraBytes = 1;
            extraTime = 2;
            extraDuration = 6;
        } else {
            extraDuration = extraTime = extraBytes = 0;
        }
        stride = poll->replyTime + extraBytes;
        if (stride > WL_POLL_MAX_DATA + 2 + extraBytes)
            return 5;
        poll->replyTime = stride * 4 + 208 + extraTime;
        frame[7] = 234 + extraDuration;
    }
#endif

    /* Round the record header and payload up to an even byte count.
     * 记录头加正文，向上对齐到半字。 */
    stride += (u32)&((struct ChildFrame *)0)->header + 1;
    stride &= ~1;
    bytes = stride;
    bytes *= count;
    tx->reply = (struct WlPollResult *)AllocWlMessage(&pollBuffers->events, bytes + (u32)&((struct WlPollResult *)0)->batch.frames);
    if (!tx->reply)
        return 8;
    tx->slots[3].active = 1;
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    tx->slots[3].starts++;
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    tx->slots[3].starts = tx->slots[3].starts + 1;
#endif
    tx->pollDeadline = poll->deadline;
    tx->replyMask = poll->peers;
    tx->receivedMask = 0;
    tx->pollLength = poll->length;
    tx->retryLimit = poll->retryLimit;
    frame[0] = 0;
    frame[1] = poll->peers;
    frame[2] = 0;
    frame[4] = 20;
    frame[5] = poll->length + 34;
    frame[6] = 0x228;
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    frame[7] += (poll->replyTime + 10) * count;
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    frame[7] = frame[7] + (poll->replyTime + 10) * count;
#endif
    CopyWlAddressTriple((u16 *)(frame + 8), WlMulticastAddress00, pollLink->bssid, pollConfig->address);
    if ((poll->flags & 0x8000) && frame[17] != 0xffff)
        sequence = 0x4000;
    else {
        sequence = 0;
        frame[17] = 0xffff;
    }
    frame[18] = poll->replyTime;
    frame[19] = poll->peers;
    frame[20] = poll->header;
    if (copy && poll->length)
        WriteWlTxData(frame + 21, poll->data, poll->length);
    if (pollOptions & 4) {
        volatile u16 *guard = (volatile u16 *)(((u32)(frame + 20) + (poll->length + 2) + 3) & ~3);
        guard[0] = 0xb6b8;
        guard[1] = 0x1d46;
    }

    tx->reply->message.operation = 0x184;
    bytes += 10 + 1;
    tx->reply->message.words = bytes / 2;
    tx->reply->batch.failed = poll->peers;
    tx->reply->batch.count = count;
    tx->reply->batch.stride = stride;
    tx->reply->batch.retries = 0;
    entry = tx->reply->batch.frames;
    for (peer = 1, mask = 2; mask; mask <<= 1, peer++) {
        if (poll->peers & mask) {
            struct ChildFrame *record = (struct ChildFrame *)entry;
            record->size = 0xffff;
            record->quality.value = 0;
            record->retries = 0;
            record->player = peer;
            entry += stride;
        }
    }
    WL_CMD_REPLY_TIME = poll->replyTime;
    WL_CMD_TOTAL_TIME = frame[7];
    start = 0x10000 - poll->startTime;
    if (!poll->deadline) {
        unsigned duration = (poll->length + 34) * 4 + 96 + (poll->replyTime * count + 904);
        unsigned ticks = DivideWlCommandTime(duration + 50, 10);
        u32 prior = LockWlCommand();
        WL_CMD_COUNT = ticks;
        WL_CMD_BUFFER = (((u32)frame & 0x3fff) >> 1) | 0x8000 | sequence;
        UnlockWlCommand(prior);
    } else {
        u32 prior = LockWlScheduledCommand();
        unsigned elapsed = DivideWlElapsedTime((start + WL_US_LOW) & 0xffff, 10);
        /* A late poll must release its reply buffer and undo the slot reservation.
         * 时间不足时释放应答缓冲区，并撤销槽位占用。 */
        if (elapsed + 3 < poll->deadline) {
            WL_CMD_COUNT = poll->deadline - elapsed - 1;
            WL_CMD_BUFFER = (((u32)frame & 0x3fff) >> 1) | 0x8000 | sequence;
            UnlockWlScheduledCommand(prior);
        } else {
            UnlockWlLateCommand(prior);
            FreeWlMessage(&pollBuffers->events, &tx->reply->message);
            tx->slots[3].active = 0;
        #if FW_REGION == INTL && FW_INTL_VERSION < 3
            tx->slots[3].starts--;
        #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
            tx->slots[3].starts = tx->slots[3].starts - 1;
        #endif
            return 5;
        }
    }
    return 0;
}

