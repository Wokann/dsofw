#include "room_packets.h"

/* Port 14 prepends this header to at most 160 bytes of data.
 * 端口 14 的分片头后面最多跟 160 字节数据。 */
struct Fragment {
    u16 command, size;
    u8 sender, reserved, count, last;
    int offset;
};

extern u16 RoomSender;
extern int ReceiveLength;
extern RoomReceiver ReceiveRoomData;
extern volatile int SendOffset;
extern u8 *RequestBuffer;
extern struct Control *ControlBuffer;
extern int RoomSendState;
extern int ControlBusy;
#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    extern u32 RequestNonce;
    extern int ControlInFlight;
    void HaltUntilReset(void);
    enum { WAIT_CONTROL = 3 };
#endif
extern int LastOffset;
extern int Relaying;
extern const u8 *RoomSource;
extern volatile int SendLength;
extern u8 *FragmentBuffer;
extern u8 *ReceiveBuffer;
extern int RoomFrameSize;
extern struct RoomQueue RequestQueue;
extern struct RoomQueue RelayQueue;

static void OnPacketSent(void *arg);
static void OnSenderDisconnect(struct PortEvent *event);
static void ReceiveFragment(struct PortEvent *event);

static void HandleFinish(struct PortEvent *event, struct Control *msg)
{
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    ControlBusy = 0;
    LastOffset = -1;
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    if (ControlInFlight)
        ControlBusy = WAIT_CONTROL;
    else
        ControlBusy = 0;
    LastOffset = -1;
#endif

    if (ReceiveRoomData && msg->accepted)
        ReceiveRoomData(RoomSender, ReceiveBuffer, ReceiveLength);
    if (!GetLocalRoomId() && RoomSendState == SENDING) {
        RoomSendState = IDLE;
        RoomSender = NO_SENDER;
    }
    ProcessRequests();
}

void OnControlPort(void *arg)
{
    struct PortEvent *event = arg;

#if FW_REGION == INTL && FW_INTL_VERSION < 3
    struct Control msg;

    if (!event->result && event->size) {
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    /* V3 copies the control frame twice and dispatches the second copy.
     * V3 连续读取两次控制帧，按第二份副本分派。 */
    struct Control first;
    struct Control msg;

    if (ServiceRoomStop())
        return;
    if (!event->result && event->size && event->state == RADIO_RECEIVED)
        MI_CpuCopy8(event->data, &first, sizeof(first));
    if (!event->result && event->size && event->state == RADIO_RECEIVED) {
#endif
        MI_CpuCopy8(event->data, &msg, sizeof(msg));
        switch (msg.command) {
        case REQUEST:
            HandleRequest(event, &msg);
            break;
        case GRANT:
            HandleGrant(event, &msg);
            break;
        case FINISH:
            HandleFinish(event, &msg);
            break;
        }
    }
}

static void ReceiveFragment(struct PortEvent *event)
{
    struct Fragment header;

    if (event->size) {
        MI_CpuCopy8(event->data, &header, sizeof(header));
        MI_CpuCopy8((u8 *)event->data + sizeof(header), ReceiveBuffer + header.offset, header.count);
        if (!GetLocalRoomId()) {
            /* The host relays each new fragment to the room. / 房主向全房间转发新分片。 */
            if (LastOffset != header.offset) {
                LastOffset = header.offset;
                if (!Relaying) {
                    Relaying = 1;
                    MI_CpuCopy8(event->data, FragmentBuffer, event->size);
                    QueueRoomSend(DATA_PORT, FragmentBuffer, event->size, TO_ROOM, OnPacketSent);
                } else {
                #if FW_REGION == INTL && FW_INTL_VERSION < 3
                    PushRoomQueue(&RelayQueue, event->data, event->size);
                #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
                    if (!PushRoomQueue(&RelayQueue, event->data, event->size)) {
                        EndRoomHostTransfer();
                        SetRoomStateIfHealthy(ROOM_ERROR);
                    }
                #endif
                }
            }
        } else {
            LastOffset = header.offset;
            if (header.last == 1 && RoomSender != NO_SENDER) {
                if (header.sender == GetLocalRoomId()) {
                    if (RoomSendState == SENDING)
                        RoomSendState = IDLE;
                    FinishPacket(1);
                }
                if (ReceiveRoomData)
                    ReceiveRoomData(RoomSender, ReceiveBuffer, ReceiveLength);
                RoomSender = NO_SENDER;
                LastOffset = -1;
            }
        }
    }
}

static void OnSenderDisconnect(struct PortEvent *event)
{
    if (RoomSender == event->player) {
        RoomSender = NO_SENDER;

    #if FW_REGION == INTL && FW_INTL_VERSION < 3
        ControlBusy = 0;
        LastOffset = -1;
    #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
        if (ControlBusy) {
            if (ControlInFlight)
                ControlBusy = WAIT_CONTROL;
            else
                ControlBusy = 0;
        }
        LastOffset = -1;
    #endif

        ResetRoomQueue(&RelayQueue);
        ProcessRequests();
    }
}

void OnDataPort(void *arg)
{
    struct PortEvent *event = arg;

#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    if (ServiceRoomStop())
        return;
#endif
    if (!event->result) {
        switch (event->state) {
        case RADIO_PEER_CONNECTED:
            break;
        case RADIO_RECEIVED:
            ReceiveFragment(event);
            break;
        case RADIO_PEER_DISCONNECTED:
            OnSenderDisconnect(event);
            break;
        }
    }
}

void RequestTransfer(void)
{
    struct Control msg;

    msg.command = REQUEST;
    msg.size = sizeof(msg);
    msg.sender = GetLocalRoomId();
    msg.mask = TO_ROOM;
    msg.length = SendLength;
    msg.nonce = NextRoomRandom();

#if FW_REGION == INTL && FW_INTL_VERSION < 3
    if (GetLocalRoomId()) {
        MI_CpuCopy8(&msg, RequestBuffer, sizeof(msg));
        MI_CpuCopy8(&msg, RequestBuffer + MIRROR_OFFSET, sizeof(msg));
        QueueRoomSend(CONTROL_PORT, RequestBuffer, sizeof(msg), TO_HOST, OnPacketSent);
    } else {
        PushRoomQueue(&RequestQueue, &msg, sizeof(msg));
        if (!ControlBusy)
            ProcessRequests();
    }
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    RequestNonce = msg.nonce;
    if (GetLocalRoomId()) {
        MI_CpuCopy8(&msg, RequestBuffer, sizeof(msg));
        QueueRoomSend(CONTROL_PORT, RequestBuffer, sizeof(msg), TO_HOST, OnPacketSent);
    } else {
        if (!PushRoomQueue(&RequestQueue, &msg, sizeof(msg))) {
            EndRoomHostTransfer();
            SetRoomStateIfHealthy(ROOM_ERROR);
            return;
        }
        if (!ControlBusy)
            ProcessRequests();
    }
#endif
}

void ProcessRequests(void)
{
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    if (!RoomQueueEmpty(&RequestQueue)) {
        ControlBusy = 2;
        LastOffset = -1;
        PopRoomQueue(&RequestQueue, ControlBuffer, sizeof(*ControlBuffer));
        MI_CpuCopy8(ControlBuffer, (u8 *)ControlBuffer + MIRROR_OFFSET, sizeof(*ControlBuffer));
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    u32 mask = Arm9DisableIrqReturnPriorMask();

    if (!RoomQueueEmpty(&RequestQueue) && !ControlBusy) {
        ControlBusy = 2;
        LastOffset = -1;
        if (ControlInFlight)
            HaltUntilReset();
        /* Keep the grant buffer until the control port reports completion.
         * 控制端口回调前不能复用授予帧的缓冲区。 */
        ControlInFlight = 1;
        PopRoomQueue(&RequestQueue, ControlBuffer, sizeof(*ControlBuffer));
        Arm9RestoreIrqMask(mask);
#endif

        ControlBuffer->command = GRANT;
        if (ControlBuffer->sender) {
            u16 bit = 1 << ControlBuffer->sender;

        #if FW_REGION == INTL && FW_INTL_VERSION < 3
            if (bit == (GetRoomRadioStatus()->connectedMask & bit)) {
                RoomSender = ControlBuffer->sender;
                ReceiveLength = ControlBuffer->length;
                QueueRoomSend(CONTROL_PORT, ControlBuffer, sizeof(*ControlBuffer), TO_ROOM, OnPacketSent);
            } else if (!RoomQueueEmpty(&RequestQueue)) {
                ProcessRequests();
            } else {
                ControlBusy = 0;
                LastOffset = -1;
            }
        #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
            if (bit == (GetRoomRadioStatus()->sendMask & bit)) {
                RoomSender = ControlBuffer->sender;
                ReceiveLength = ControlBuffer->length;
                QueueRoomSend(CONTROL_PORT, ControlBuffer, sizeof(*ControlBuffer), TO_ROOM, OnPacketSent);
            } else {
                ControlInFlight = 0;
                if (!RoomQueueEmpty(&RequestQueue)) {
                    ControlBusy = 0;
                    ProcessRequests();
                } else {
                    ControlBusy = 0;
                    LastOffset = -1;
                }
            }
        #endif
        } else {
            QueueRoomSend(CONTROL_PORT, ControlBuffer, sizeof(*ControlBuffer), TO_ROOM, OnPacketSent);
            if (RoomSendState == REQUESTED) {
                RoomSendState = SENDING;
                RoomSender = 0;
                SendNextFragment();
            }
        }
#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    } else {
        Arm9RestoreIrqMask(mask);
#endif
    }
}

void FinishPacket(int accepted)
{
    struct Control msg;

    msg.command = FINISH;
    msg.size = sizeof(msg);
    msg.sender = GetLocalRoomId();
    msg.mask = TO_ROOM;
    msg.accepted = accepted;
    MI_CpuCopy8(&msg, ControlBuffer, sizeof(msg));
    QueueRoomSend(CONTROL_PORT, ControlBuffer, sizeof(msg), TO_HOST, OnPacketSent);
}

void SendNextFragment(void)
{
    int remaining = SendLength - SendOffset;
    int count = remaining > FRAGMENT_SIZE ? FRAGMENT_SIZE : remaining;

    if (count > 0) {
        struct Fragment header;
        enum { MORE, LAST } last;

        header.command = FRAGMENT;
        header.size = count + sizeof(header);
        header.sender = GetLocalRoomId();
        header.count = count;
        if (remaining - count > 0)
            last = MORE;
        else
            last = LAST;
        header.last = last;
        header.offset = SendOffset;
        MI_CpuCopy8(&header, FragmentBuffer, sizeof(header));
        MI_CpuCopy8(RoomSource + SendOffset, FragmentBuffer + sizeof(header), count);
    #if FW_REGION == INTL && FW_INTL_VERSION < 3
        MI_CpuCopy8(FragmentBuffer, FragmentBuffer + MIRROR_OFFSET, count + sizeof(header));
    #endif
        if (!GetLocalRoomId())
            QueueRoomSend(DATA_PORT, FragmentBuffer, count + sizeof(header), TO_ROOM, OnPacketSent);
        else
            QueueRoomSend(DATA_PORT, FragmentBuffer, count + sizeof(header), TO_HOST, OnPacketSent);
        if (SendOffset < LastOffset + 10 * FRAGMENT_SIZE)
            SendOffset += count;
    }
}

static void OnPacketSent(void *arg)
{
    struct SendEvent *event = arg;
    struct Fragment header;

    if (event->port == DATA_PORT) {
        if (Relaying) {
            Relaying = 0;
            if (!RoomQueueEmpty(&RelayQueue)) {
                Relaying = 1;
                PopRoomQueue(&RelayQueue, FragmentBuffer, sizeof(header) + FRAGMENT_SIZE);
            #if FW_REGION == INTL && FW_INTL_VERSION < 3
                MI_CpuCopy8(FragmentBuffer, FragmentBuffer + MIRROR_OFFSET, sizeof(header) + FRAGMENT_SIZE);
            #endif
                MI_CpuCopy8(FragmentBuffer, &header, sizeof(header));
                QueueRoomSend(DATA_PORT, FragmentBuffer, sizeof(header) + FRAGMENT_SIZE, TO_ROOM, OnPacketSent);
            }
        } else if (SendLength == SendOffset && SendLength && !GetLocalRoomId() && RoomSendState == SENDING) {
            if (ReceiveRoomData)
                ReceiveRoomData(0, RoomSource, SendLength);

        #if FW_REGION == INTL && FW_INTL_VERSION < 3
            ControlBusy = 0;
            RoomSendState = IDLE;
        #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
            if (ControlInFlight)
                ControlBusy = WAIT_CONTROL;
            else
                ControlBusy = 0;
            RoomSendState = IDLE;
        #endif

            SendLength = 0;
            SendOffset = 0;
            LastOffset = -1;
            ProcessRequests();
        } else {
            if (!GetLocalRoomId()) {
                MI_CpuCopy8(event->data, &header, sizeof(header));
                LastOffset = header.offset;
            }
            SendNextFragment();
        }
#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    } else if (event->port == CONTROL_PORT && event->data == ControlBuffer) {
        ControlInFlight = 0;
        if (ControlBusy == WAIT_CONTROL && !GetLocalRoomId()) {
            ControlBusy = 0;
            ProcessRequests();
        }
#endif
    }
}
