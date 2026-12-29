#include "nitro/mi.h"
#include "room_packets.h"

struct PendingSend {
    void *packet;
    RadioCallback done;
    u16 reserved, port, size, receivers;
};

ROOM_STATE u16 RoomSender __attribute__((aligned(4)));
ROOM_STATE int ReceiveLength;
ROOM_STATE RoomReceiver ReceiveRoomData;
ROOM_STATE volatile int SendOffset;
ROOM_STATE u8 *RequestBuffer;
ROOM_STATE struct Control *ControlBuffer;
ROOM_STATE int RoomSendState;
ROOM_STATE int ControlBusy;
int ReceiveCapacity;
enum { PACKET_BUFFER_SIZE = 512 };
ROOM_STATE int LastOffset;
ROOM_STATE int Relaying;
ROOM_STATE const u8 *RoomSource;
ROOM_STATE volatile int SendLength;
ROOM_STATE u8 *FragmentBuffer;
ROOM_STATE u8 *ReceiveBuffer;
ROOM_STATE int RoomFrameSize;
ROOM_STATE struct RoomQueue RequestQueue;
ROOM_STATE struct RoomQueue RelayQueue;
ROOM_STATE struct {
    int busy;
    struct RoomQueue queue;
} Outgoing;

int SetRadioDataWithArg(RadioCallback callback, void *arg, void *packet, u16 size,
                        u16 mask, u16 port, u16 priority);
static void OnRoomSent(void *arg);
static RoomRequest SendNextFrame(void);

void InitRoomSends(void)
{
    Outgoing.busy = 0;
    InitRoomQueue(&Outgoing.queue, sizeof(struct PendingSend));
}

void FreeRoomSends(void)
{
    FreeRoomQueue(&Outgoing.queue);
}

void ResetRoomSends(void)
{
    Outgoing.busy = 0;
    ResetRoomQueue(&Outgoing.queue);
}

int RoomSendIdle(void)
{
    if (RoomQueueEmpty(&Outgoing.queue) && !Outgoing.busy)
        return 1;
    return 0;
}

int QueueRoomSend(u16 port, void *packet, u16 size, u16 receivers, RadioCallback done)
{
    struct PendingSend frame;
    int i;

    frame.reserved = 0;
    frame.port = port;
    frame.packet = packet;
    frame.size = size;
    frame.done = 0;
    if (receivers != TO_HOST) {
        /* Address players 1-15 in five groups. Only the final send runs the callback.
         * 把 1 至 15 号成员分成五组，最后一组发送完成才回调。 */
        for (i = 0; i < 5; i++) {
            frame.receivers = 7 << (3 * i + 1);
            if (i == 4)
                frame.done = done;
            else
                frame.done = 0;

            PushRoomQueue(&Outgoing.queue, &frame, sizeof(frame));
        }
    } else {
        frame.receivers = TO_HOST;
        frame.done = done;
        PushRoomQueue(&Outgoing.queue, &frame, sizeof(frame));
    }
    if (!Outgoing.busy)
        SendNextFrame();
    return 1;
}

static RoomRequest SendNextFrame(void)
{
    if (!RoomQueueEmpty(&Outgoing.queue)) {
        struct PendingSend frame;
        int result;

        MI_CpuFill8(&frame, 0, sizeof(frame));
        PopRoomQueue(&Outgoing.queue, &frame, sizeof(frame));
        result = SetRadioDataWithArg(OnRoomSent, (void *)frame.done, frame.packet, frame.size,
                                     frame.receivers, frame.port, 2);

        if (result != RADIO_PENDING && result != 7)
            return 0;
        Outgoing.busy = 1;
    }
    return 1;
}

static void OnRoomSent(void *arg)
{
    struct SendEvent *event = arg;

    if (!event->result) {
        Outgoing.busy = 0;
        /* The completion callback may already have started the next send.
         * 完成回调可能已启动下一次发送。 */
        if (event->arg)
            ((RadioCallback)event->arg)(event);
        if (!Outgoing.busy)
            SendNextFrame();
    } else {
        RoomNetworkState = ROOM_ERROR;
    }
}

void InitRoomPackets(int size)
{
    RoomSendState = IDLE;
    ControlBusy = 0;

    ReceiveCapacity = size;
    RoomSender = NO_SENDER;

    ReceiveRoomData = 0;
    LastOffset = -1;
    if (RoomAlloc) {
        ReceiveBuffer = RoomAlloc(size, 32);
        RequestBuffer = RoomAlloc(PACKET_BUFFER_SIZE, 32);
        ControlBuffer = RoomAlloc(PACKET_BUFFER_SIZE, 32);
        FragmentBuffer = RoomAlloc(PACKET_BUFFER_SIZE, 32);
    }
    RoomFrameSize = 192;

    InitRoomQueue(&RequestQueue, sizeof(struct Control));
    InitRoomQueue(&RelayQueue, RoomFrameSize);

    SetPortCallback(CONTROL_PORT, OnControlPort, 0);
    SetPortCallback(DATA_PORT, OnDataPort, 0);
}

void FreeRoomPackets(void)
{
    SetPortCallback(CONTROL_PORT, 0, 0);
    SetPortCallback(DATA_PORT, 0, 0);
    FreeRoomQueue(&RelayQueue);
    FreeRoomQueue(&RequestQueue);
    if (RoomFree) {
        RoomFree(FragmentBuffer);
        RoomFree(ControlBuffer);
        RoomFree(RequestBuffer);
        RoomFree(ReceiveBuffer);
    }
}

int CanQueueRoomPacket(void)
{
    if ((unsigned)(RoomNetworkState - ROOM_CLIENT) <= ROOM_HOST - ROOM_CLIENT && !RoomSendState)
        return 1;
    return 0;
}

int QueueRoomPacket(const void *packet, unsigned size)
{
    u32 mask = Arm9DisableIrqReturnPriorMask();

    if (CanQueueRoomPacket()) {
        RoomSendState = REQUESTED;
        SendLength = size;
        RoomSource = packet;
        SendOffset = 0;
        LastOffset = -1;
        RequestTransfer();
        Arm9RestoreIrqMask(mask);
        return 1;
    }
    Arm9RestoreIrqMask(mask);
    return 0;
}

void SetRoomReceiveHandler(RoomReceiver receive)
{
    u32 mask = Arm9DisableIrqReturnPriorMask();

    ReceiveRoomData = receive;
    Arm9RestoreIrqMask(mask);
}

void ResetRoomPackets(void)
{
    u32 mask = Arm9DisableIrqReturnPriorMask();

    RoomSender = NO_SENDER;
    RoomSendState = IDLE;
    ControlBusy = 0;
    ResetRoomQueue(&RelayQueue);
    ResetRoomQueue(&RequestQueue);
    Arm9RestoreIrqMask(mask);
    SetPortCallback(CONTROL_PORT, OnControlPort, 0);
    SetPortCallback(DATA_PORT, OnDataPort, 0);
}

void HandleRequest(struct PortEvent *event, struct Control *msg)
{
    if (!GetLocalRoomId()) {
        PushRoomQueue(&RequestQueue, event->data, event->size);

        if (!ControlBusy)
            ProcessRequests();
    }
}

void HandleGrant(struct PortEvent *event, struct Control *msg)
{
    ReceiveLength = msg->length;
    RoomSender = msg->sender;
    if (msg->sender == GetLocalRoomId()) {
        if (RoomSendState == REQUESTED) {
            RoomSendState = SENDING;
            SendNextFragment();
        } else {
            FinishPacket(0);
        }
    }
}
