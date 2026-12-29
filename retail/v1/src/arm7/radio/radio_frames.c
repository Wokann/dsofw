#include "radio_service.h"

int FinishRadioSend(int failed, u16 failedMask)
{
    struct RadioStatus *status = GetWirelessService()->state->status;
    struct RadioSend *entries = status->entries;
    int priority;
    int retry = 0;
    int parent;
    int connected;

    if (status->state == RADIO_PARENT_TRANSFER)
        parent = 1;
    else if (status->state == RADIO_CHILD_TRANSFER)
        parent = 0;
    else
        return 0;
    LockRadioQueue(&status->sendLock);
    if (!status->sending) {
        UnlockRadioQueue(&status->sendLock);
        return 0;
    }

    connected = parent == 1 ? status->sendMask : 1;
    for (priority = 0; priority < SEND_PRIORITIES; priority++) {
        struct SendList *active = &status->active[priority];
        u16 tail = NO_SEND, head = NO_SEND;
        u16 index;

        for (index = active->head; index != NO_SEND; index = active->head) {
            struct RadioSend *entry = &entries[index];
            if ((entry->receivers & (u16)connected) && (failed || (failedMask & entry->receivers))
                && ((entry->port & 8) || entry->retries)) {
                retry = 1;
                if (entry->retries)
                    entry->retries--;
                if (!failed)
                    entry->receivers &= failedMask;

                if (entry->next == NO_SEND)
                    active->tail = NO_SEND;
                active->head = entry->next;
                entry->next = NO_SEND;
                if (tail == NO_SEND)
                    head = index;
                else
                    entries[tail].next = index;
                tail = index;
            } else {
                struct SendEvent *event = BeginRadioReply();
                event->command = 129;
                if (!(entry->receivers & (u16)connected)) {
                    event->result = RADIO_SUCCESS;
                    entry->receivers = 0;
                } else if (failed || (failedMask & entry->receivers)) {
                #if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
                    if (!failed)
                        entry->receivers &= failedMask & (u16)connected;
                #endif
                    event->result = 15;
                } else {
                    event->result = RADIO_SUCCESS;
                }
                event->state = 20;
                event->port = entry->port;
                event->receivers = entry->receivers;
                event->size = entry->size;
                event->data = entry->data;
                event->callback = entry->callback;
                event->arg = entry->arg;
                event->sequence = entry->sequence;
                SendRadioReply(event);

                if (entry->next == NO_SEND)
                    active->tail = NO_SEND;
                active->head = entry->next;
                entry->next = NO_SEND;
                if (status->freeList.tail == NO_SEND)
                    status->freeList.head = index;
                else
                    entries[status->freeList.tail].next = index;
                status->freeList.tail = index;
            }
        }
        /* Prepend retries in their original order. / 重试项按原顺序插回队首。 */
        if (tail != NO_SEND) {
            entries[tail].next = status->pending[priority].head;
            if (status->pending[priority].tail == NO_SEND)
                status->pending[priority].tail = tail;
            status->pending[priority].head = head;
        }
    }
    status->sending = 0;
    UnlockRadioQueue(&status->sendLock);
    return retry;
}

void ReceiveRadioFrame(u16 player, u16 firstHeader, unsigned char *data, int remaining, void *receive)
{
    struct RadioStatus *status = GetWirelessService()->state->status;
    int first;
    unsigned char *payload;
    u16 port;

#if FW_REGION == INTL && FW_INTL_VERSION < 3
    u16 *sequences;

    if (!remaining || (u32)remaining > status->receiveSize || player == status->playerId)
        return;
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    if (!remaining || (u32)remaining > status->receiveSize || player == status->playerId)
        return;
    if (player >= 16)
        return;
#endif

    first = 1;
    if (remaining & 1)
        return;

#if FW_REGION == INTL && FW_INTL_VERSION < 3
    sequences = status->sequences[player];
    while (remaining > 0) {
        u16 sequence = 0xffff;
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    while (remaining > 0) {
#endif
        u16 *header;
        u16 flags;
        int size, directed, sequenced, total;
        unsigned char *extra;
    #if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
        u16 sequence = 0xffff;
    #endif

        /* Only the first header is passed separately. / 只有首个包头由驱动单独传入。 */
        if (first == 1) {
            first = 0;
            header = &firstHeader;
        } else {
            header = (u16 *)data;
            data += 2;
            remaining -= 2;
        }
        flags = *header;
        size = (flags & 255) * 2;
        directed = (flags & 0x1000) ? 1 : 0;
        sequenced = (flags & 0x800) ? 1 : 0;
        total = size + (sequenced ? 2 : 0) + (directed ? 2 : 0);
        remaining -= total;
        if (remaining < 0)
            return;
        port = (flags & 0xf00) >> 8;
        payload = data;
        extra = data + size;
        data += total;
        if (sequenced == 1) {
        #if FW_REGION == INTL && FW_INTL_VERSION < 3
            u16 *last = &sequences[port & 7];
            sequence = *(u16 *)extra;
            extra += 2;
            /* Bit zero marks an uninitialised sequence. / 最低位为 1 表示尚未记录序号。 */
            if (*last & 1) {
        #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
            u16 *last = &status->sequences[player][port & 7];
            int previous = *last;
            sequence = *(u16 *)extra;
            extra += 2;
            /* Bit zero marks an uninitialised sequence. / 最低位为 1 表示尚未记录序号。 */
            if (previous & 1) {
        #endif
                *last = sequence << 1;
            } else {
                sequence <<= 1;
            #if FW_REGION == INTL && FW_INTL_VERSION < 3
                if (*last == sequence)
            #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
                /* Ignore duplicates and recent older frames. / 略过重复帧和近期旧帧。 */
                if ((u16)(previous - sequence) < 128)
            #endif
                    continue;
                *last = sequence;
            }
        }
        if (directed == 1 && !(*(u16 *)extra & (1 << status->playerId)))
            continue;
        if (size > 0) {
            struct PortEvent *event = BeginRadioReply();
            event->command = 130;
            event->result = RADIO_SUCCESS;
            event->state = 21;
            event->port = port;
            event->receive = receive;
            event->data = payload;
            event->size = size;
            event->player = player;
            event->localPlayer = status->playerId;
            event->sequence = sequence;
            SendRadioReply(event);
        }
    }
}
