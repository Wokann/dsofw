#include "nitro/mi.h"
#include "arm9/cache.h"
#include "radio_work.h"
#include "message_queue.h"
#include "system_work.h"
#include "dma.h"

enum { RADIO_TAG = 10, COMMAND_COUNT = 10, COMMAND_BYTES = 256 };

/* MWCC ARM passes each radio argument in one word, even after a u16 count.
 * MWCC ARM 为每个参数分配一个字，半字参数 count 也占一个字。 */
#define FIRST_ARGUMENT(last) ((unsigned char *)((u32)&(last) & ~3u) + 4)
#define NEXT_ARGUMENT(args) (*(u32 *)(((args) += 4) - 4))

static u16 RadioInitialized;
static struct RadioWork *Radio;
static struct {
    struct MessageQueue queue;
    void *messages[COMMAND_COUNT];
} CommandQueue;
static struct {
    struct PortEvent event;
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    unsigned char unknown[0x34];
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    unsigned char reserved[0x48 - sizeof(struct PortEvent)];
#endif
} Port;
static struct RadioPacket Commands[COMMAND_COUNT] __attribute__((aligned(32)));

void InitPxi(void);
void Arm9SetPxiReceiveCallback(u32 tag, void (*callback)(u32, u32, int));
int IsPxiCallbackReady(u32 tag, u32 cpu);
int SendPxiWord(u32 tag, u32 data, int error);
void HaltUntilReset(void);
static void AcknowledgeRadio(void);
static void OnRadioMessage(u32 tag, u32 data, int error);
static int ReleaseRadio(void);

int PrepareRadio(void *work, u16 dma)
{
    int i;
    if (RadioInitialized)
        return 3;
    RadioInitialized = 1;
    if (!work) {
        RadioInitialized = 0;
        return 6;
    }
    if (dma > 3) {
        RadioInitialized = 0;
        return 6;
    }
    if ((u32)work & 31) {
        RadioInitialized = 0;
        return 6;
    }
    InitPxi();
    if (!IsPxiCallbackReady(RADIO_TAG, 1)) {
        RadioInitialized = 0;
        return 4;
    }

    InvalidateDataCacheRange(work, 0x1300);

#if FW_REGION == INTL && FW_INTL_VERSION < 3
    DmaFill32(dma, work, 0, 0x1300);
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    {
        volatile u32 zero = 0;
        MIi_CpuClear32(zero, work, 0x1300);
    }
#endif
    Radio = work;
    Radio->system = (unsigned char *)work + sizeof(*Radio);
    Radio->status = (struct RadioStatus *)(Radio->system + 0x100);
    Radio->request = (unsigned char *)Radio->status + 0xa00;
    Radio->response = Radio->request + COMMAND_BYTES;
    AcknowledgeRadio();
    Radio->dma = dma;
    Radio->field13C = 0;
    for (i = 0; i < 16; i++)
        SetPortCallback(i, 0, 0);
    InitMessageQueue(&CommandQueue.queue, CommandQueue.messages, COMMAND_COUNT);
    for (int j = 0; j < COMMAND_COUNT; j++)
        SendMessage(&CommandQueue.queue, &Commands[j], MESSAGE_BLOCK);
    Arm9SetPxiReceiveCallback(RADIO_TAG, OnRadioMessage);
    return 0;
}

static int ReleaseRadio(void)
{
    int result;
    if (CheckRadioInit())
        return 3;
    result = CheckRadioState(1, 0);
    if (result)
        return result;
    AcknowledgeRadio();
    Arm9SetPxiReceiveCallback(RADIO_TAG, 0);
    Radio = 0;
    RadioInitialized = 0;
    return 0;
}

void RegisterRadioCallback(int command, RadioCallback callback)
{
    Radio->callbacks[command] = callback;
}

int SendRadioCommand(u16 command, u16 count, ...)
{
    struct RadioPacket *packet;
    unsigned char *args;
    int i, result;
    ReceiveMessage(&CommandQueue.queue, (void **)&packet, MESSAGE_BLOCK);
    /* Zero additional words means the caller has filled the request buffer.
     * 没有附加参数时，直接复制调用方准备好的请求。 */
    if (!count) {
        CleanDataCacheRange(Radio->request, COMMAND_BYTES);
        InvalidateDataCacheRange(packet, COMMAND_BYTES);
        DmaCopy32(Radio->dma, Radio->request, packet, COMMAND_BYTES);
    }
    packet->command = command;
    args = FIRST_ARGUMENT(count);
    for (i = 0; i < count; i++)
        packet->arguments[i] = NEXT_ARGUMENT(args);
    CleanDataCacheRange(packet, COMMAND_BYTES);
    result = SendPxiWord(RADIO_TAG, (u32)packet, 0);
    SendMessage(&CommandQueue.queue, packet, MESSAGE_BLOCK);
    if (result < 0)
        return 8;
    return 2;
}

struct RadioWork *GetRadioWork(void)
{
    return Radio;
}

int CheckRadioInit(void)
{
    if (RadioInitialized)
        return 0;
    return 3;
}

int CheckRadioReady(void)
{
    int result = CheckRadioInit();
    if (result)
        return result;
    InvalidateDataCacheRange(&Radio->status->state, 2);
    if (Radio->status->state <= 1)
        return 3;
    return 0;
}

int CheckRadioState(int count, ...)
{
    int result = CheckRadioInit();
    u16 state;
    unsigned char *args;
    if (result)
        return result;
    InvalidateDataCacheRange(&Radio->status->state, 2);
    state = Radio->status->state;
    result = 3;
    args = FIRST_ARGUMENT(count);
    while (count) {
        if (NEXT_ARGUMENT(args) == state)
            result = 0;
        count--;
    }
    return result;
}

static void OnRadioMessage(u32 tag, u32 data, int error)
{
    struct PortEvent *event = (struct PortEvent *)data;
    if (error)
        return;

    InvalidateDataCacheRange(Radio->response, COMMAND_BYTES);
    InvalidateDataCacheRange(Radio->status, 0xa00);
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    if (event->command >= (int)RADIO_CALLBACK_COUNT) {
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    if (event->command >= (unsigned)RADIO_CALLBACK_COUNT) {
#endif
        if (event->command == 128) {
            if (event->result == 19)
                HaltUntilReset();
            if (Radio->indication)
                Radio->indication(event);
        } else if (event->command == 130) {
            if (Radio->ports[event->port]) {
                event->arg = Radio->portArgs[event->port];
                InvalidateDataCacheRange(event->receive, Radio->status->receiveBytes);
                Radio->ports[event->port](event);
            }
        } else if (event->command == 129) {
            struct SendEvent *sent = (struct SendEvent *)event;
            sent->command = 15;
            if (sent->callback)
                sent->callback(sent);
        }
    } else {
        if (event->command == 14 && (event->state == 11 || event->state == 12) && !event->result)
            InvalidateDataCacheRange(event->receive, Radio->status->receiveBytes);
        if (Radio->callbacks[event->command])
            Radio->callbacks[event->command](event);
        if (event->command == 8 || event->command == 12) {
            u16 state, player;
            u16 *address;
            u16 i;
            if (event->command == 8) {
                struct PeerEvent *parent = (struct PeerEvent *)event;
                state = parent->state;
                player = parent->player;
                address = parent->address;
            } else if (event->command == 12) {
                struct PeerEvent *child = (struct PeerEvent *)event;
                state = child->state;
                player = child->player;
                address = child->address;
            }
            if (state == RADIO_PEER_CONNECTED || state == RADIO_PEER_DISCONNECTED) {
                /* Broadcast peer changes through every registered port.
                 * 连接和断开事件会通知所有已登记的端口。 */
                Port.event.command = 130;
                Port.event.result = 0;
                Port.event.state = state;
                Port.event.receive = 0;
                Port.event.data = 0;
                Port.event.size = 0;
                Port.event.player = player;
                Port.event.sequence = 0xffff;
                MIi_CpuCopy16(address, Port.event.address, 6);
                for (i = 0; i < 16; i++) {
                    Port.event.port = i;
                    if (Radio->ports[i]) {
                        Port.event.arg = Radio->portArgs[i];
                        Radio->ports[i](&Port.event);
                    }
                }
            }
        }
        if (event->command == 2 && !event->result) {
            ReleaseRadio();
            return;
        }
    }
    InvalidateDataCacheRange(Radio->response, COMMAND_BYTES);
    AcknowledgeRadio();
}

static void AcknowledgeRadio(void)
{
    u16 *control = (u16 *)&SYSTEM_WORK->wirelessCallbackControl;
    if (*control & 1)
        *control &= ~1;
}
