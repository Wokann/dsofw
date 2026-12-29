#include "radio_service.h"

#define RADIO_TIMESTAMP (*(volatile u16 *)0x048080f8)

void FillRadio16(u16 value, void *dst, u32 size);
u16 RadioFrameDeadline(u16 length, u16 receiveSize, u16 receivers);
static int PackRadioFrame(u16 receivers, int space, u16 *header, u16 *data, u16 *mask, u16 *size);

void InitSendQueue(void)
{
    struct RadioStatus *status = GetWirelessService()->state->status;
    volatile u16 zero;
    u16 i;

    /* Chain all 64 slots on the free list. / 初始时将 64 个槽位串成空闲链表。 */
    LockRadioQueue(&status->sendLock);
    zero = 0;
    FillRadio16(zero, status->entries, sizeof(status->entries));
    for (i = 0; i < SEND_SLOTS - 1; i++)
        status->entries[i].next = i + 1;
    status->entries[i].next = NO_SEND;
    status->freeList.head = 0;
    status->freeList.tail = i;
    for (i = 0; i < SEND_PRIORITIES; i++) {
        status->pending[i].head = NO_SEND;
        status->pending[i].tail = NO_SEND;
        status->active[i].head = NO_SEND;
        status->active[i].tail = NO_SEND;
    }
    UnlockRadioQueue(&status->sendLock);
}

void SendChildRadioData(void)
{
    u32 work[128];
    u16 mask, length, header;
    struct RadioStatus *status = GetWirelessService()->state->status;
    void *data = status->send;

    if (PackRadioFrame(1, status->sendSize, &header, data, &mask, &length) == 0) {
        if (status->inSync == 1)
            header |= 0x8000;
        if (SendChildFrame(work, length, header, data)->result == 0)
            status->childSent = 1;
    }
}

void SendParentRadioData(u16 receivers)
{
    u32 work[128];
    u16 mask, length, header;
    struct RadioStatus *status = GetWirelessService()->state->status;
    int pollAll = 0;
    void *data = status->send;
    u16 space = status->sendSize;
    u16 start, receiveSize, timestamp, deadline, targets;

    if (status->broadcast == 1) {
        receivers = 0xffff;
        status->broadcast = 0;
    }
    if (status->pollAll == 1) {
        receivers = 0xffff;
        pollAll = 1;
        space = 0;
        status->pollAll = 0;
    }
    if (PackRadioFrame(receivers, space, &header, data, &mask, &length) == 1)
        return;

    receiveSize = status->receiveSize + 2;
    timestamp = RADIO_TIMESTAMP;
    if (status->roundsLeft == 1) {
        start = 0;
        deadline = RadioFrameDeadline(length, receiveSize, receivers);
        header |= 0x8000;
    } else {
        deadline = 0;
        start = 0;
    }
    if (status->useSendMask == 1) {
        if (!pollAll) {
            targets = mask & status->connectedMask;
        } else {
            targets = status->connectedMask;
            deadline = 0;
            receiveSize = 0;
            status->roundsLeft++;
            header &= ~0x8000;
        }
    } else {
        targets = receivers & status->connectedMask;
    }
    SendParentFrame(work, 0, start, receiveSize, targets, deadline, timestamp, length, header, data);
#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    status->lastParentMask = targets;
    status->lastParentHeader = header;
#endif
}

#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
/* Reuse the previous frame header without packing a new payload.
 * 沿用上次的帧头，不再组装新的负载。 */
void RetryParentFrame(u16 receivers)
{
    u32 work[128];
    struct WirelessService *service = GetWirelessService();

    SendParentFrame(work, 0x8004, 0, 0, receivers, 0, RADIO_TIMESTAMP, 0, service->state->status->lastParentHeader, 0);
}
#endif

/* The driver carries the first header separately. Subsequent headers go in the payload.
 * 首个包头单独交给驱动，后续包头写在载荷中。 */
static int PackRadioFrame(u16 receivers, int space, u16 *header, u16 *data, u16 *mask, u16 *size)
{
    struct WirelessService *service = GetWirelessService();
    struct RadioStatus *status = service->state->status;
    u16 blocked, connected;
    int first, parent;
    u16 selected, length;
    struct RadioSend *entries;
    u16 priority;

    if (status->state == RADIO_PARENT_TRANSFER)
        parent = 1;
    else if (status->state == RADIO_CHILD_TRANSFER)
        parent = 0;
    else
        return 1;

    selected = 0;
    *header = 0;
    *mask = 0;
    *size = 0;
    length = 0;
    connected = parent == 1 ? status->sendMask : 1;
    if (space < 0)
        return 1;

    blocked = 0;
    first = 1;
    LockRadioQueue(&status->sendLock);
    if (status->sending == 1) {
        UnlockRadioQueue(&status->sendLock);
        return 1;
    }
    status->sending = 1;
    entries = status->entries;
    for (priority = 0; priority < SEND_PRIORITIES && space > 2; priority++) {
        struct SendList *pending = &status->pending[priority];
        struct SendList *active = &status->active[priority];
        u16 *link = &pending->head;
        u16 previous = NO_SEND;
        u16 index;

        for (index = pending->head; index != NO_SEND && space > 2;
             index = index != NO_SEND ? entries[index].next : pending->head) {
            struct RadioSend *entry = &entries[index];
            u16 targets;
            u16 portBit = 1 << entry->port;
            int sequenced, directed;

        #if FW_REGION == INTL && FW_INTL_VERSION < 3
                if ((u16)(blocked & portBit))
                    continue;
                blocked |= portBit;
                targets = entry->receivers & connected;
                if (parent && (targets & ~(connected & receivers) & ~1))
                    continue;
        #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
            do {
                if ((u16)(blocked & portBit))
                    break;
                blocked |= portBit;
                targets = entry->receivers & connected;
                if (parent && (targets & ~(connected & receivers) & ~1))
                    break;
        #endif

                sequenced = (entry->port & 8) ? 1 : 0;
                directed = parent && (entry->receivers | 1) != 0xffff ? 1 : 0;
                if ((entry->size & 1) == 1)
                    entry->size++;
                if (entry->size + (first ? 0 : 2) + (sequenced ? 2 : 0) + (directed ? 2 : 0) <= space) {
                    if (!first) {
                        header = data;
                        *header = 0;
                        data++;
                        length += 2;
                        space -= 2;
                    }
            #if FW_REGION == INTL && FW_INTL_VERSION < 3
                    *header |= (entry->port << 8) & 0xf00;
                    *header |= (entry->size / 2u) & 0xff;
            #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
                    *header |= ((entry->port << 8) & 0xf00) | ((entry->size / 2u) & 0xff);
            #endif
                    CopyRadioPayload(service->dma, entry->data, data, entry->size);
                    data = (u16 *)((unsigned char *)data + (entry->size & ~1));
                    length += entry->size;
                    space -= entry->size;
                    if (sequenced == 1) {
                        u16 sequence;
                        if (entry->sequence & 1) {
                            sequence = status->sequences[status->playerId][entry->port & 7]++;
                            entry->sequence = sequence << 1;
                        } else {
                            sequence = (entry->sequence >> 1) & 0x7fff;
                        }
                        *data++ = sequence;
                        length += 2;
                        space -= 2;
                    }
                    if (directed == 1) {
                        *header |= 0x1000;
                        *data++ = targets;
                        length += 2;
                        space -= 2;
                    }
                    if (first == 1)
                        first = 0;

                    /* Move the selected entry to the in-flight list. / 把已组帧的项移至发送中队列。 */
                    if (pending->tail == index)
                        pending->tail = previous;
                    *link = entry->next;
                    entry->next = NO_SEND;
                    if (active->tail == NO_SEND)
                        active->head = index;
                    else
                        entries[active->tail].next = index;
                    active->tail = index;
                    blocked &= ~portBit;
                    selected |= entry->receivers;
                    index = previous;
                    if (status->singlePacket == 1)
                        goto done;
                }
        #if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
            } while (0);
        #endif
            if (index != NO_SEND)
                link = &entries[index].next;
            else
                link = &pending->head;
            previous = index;
        }
    }
done:
    *mask = selected;
    *size = length;
    UnlockRadioQueue(&status->sendLock);
    return 0;
}

int QueueRadioSend(u16 priority, u16 port, u16 receivers, void *data, u16 size,
                   RadioCallback callback, void *arg)
{
    struct RadioStatus *status = GetWirelessService()->state->status;
    struct RadioSend *entries = status->entries;
    struct SendList *queue = &status->pending[priority];
    struct RadioSend *entry;
    u16 index;

    /* Ports 8–15 carry an extra sequence number. / 端口 8–15 另带两字节序号。 */
    if (!size)
        return 6;
    if (size + ((port & 8) ? 2 : 0) > status->sendSize)
        return 6;

    LockRadioQueue(&status->sendLock);
    index = status->freeList.head;
    if (index == NO_SEND) {
        UnlockRadioQueue(&status->sendLock);
        return 10;
    }
    entry = &entries[index];
    status->freeList.head = entry->next;
    if (status->freeList.tail == index)
        status->freeList.tail = NO_SEND;
    entry->port = port;
    entry->receivers = receivers;
    entry->data = data;
    entry->size = size;
    entry->callback = callback;
    entry->arg = arg;
    entry->next = NO_SEND;
    entry->sequence = 0xffff;
    entry->retries = status->retryCount;
    if (queue->tail == NO_SEND)
        queue->head = index;
    else
        entries[queue->tail].next = index;
    queue->tail = index;
    UnlockRadioQueue(&status->sendLock);
    return RADIO_QUEUED;
}
