#include "wl_fragment.h"

#define RX_CURSOR (*(volatile u16 *)0x0480805a)
#define RX_BASE ((u16 *)0x04804000)
#define RX_END ((u16 *)0x04805f60)
#define POWER_STATE (*(volatile u16 *)0x0480803c)

void StartWlTx(int channel);
void StartWlGroupTx(void);
void DrainWlRxRing(void);
struct WlRxFrame *ReadWlFrame(const u16 *src, unsigned length);
void ReceiveWlBeacon(struct WlRxFrame *frame);
void ReceiveWlFrame118(struct WlRxFrame *frame);
int ReceiveWlFrame228(struct WlRxFrame *frame);
int ReceiveWlFrame218(struct WlRxFrame *frame);

#define CallWlRxError FlagWlError
#define buffers (&WL_DEVICE->buffers)
#define rxState (&WL_DEVICE->rx)

void DrainWlRxRing(void)
{
    unsigned processed = 0;

    for (; ; processed++) {
        unsigned cursor = RX_CURSOR;
        u16 *p;
        u16 *word;

        unsigned next, length, flags;
        struct WlRxFrame *frame;
        int release;

        if (cursor == rxState->rxEnd)
            break;
        p = RX_BASE + cursor;
        /* The next cursor and length can wrap independently.
         * 下一条记录的游标和长度字段可能分别跨过环形缓冲区末尾。 */
        word = p + 1;
        if (word < RX_END)
            next = p[1];
        else
            next = *(u16 *)((u8 *)word - WL_DEVICE->link.rxRingBytes);
        if (*p == 0xffff) {
            RX_CURSOR = next;
            continue;
        }
        word = p + 4;
        if (word < RX_END)
            length = p[4];
        else
            length = *(u16 *)((u8 *)word - WL_DEVICE->link.rxRingBytes);

        frame = ReadWlFrame(p, length);
        RX_CURSOR = next;
        if (!frame) {
            if ((*p & 15) == 12)
                CallWlRxError(16);
            else
                CallWlRxError(8);
            continue;
        }
        if ((WL_DEVICE->rxOptions & 8) && (frame->rx.mac.control.value & 0x4000))
            rxState->deferredResets = 0;
        flags = frame->rx.flags;
        /* A successful queue transfer hands ownership to another task.
         * 转入接收队列后由对应任务释放消息。 */
        release = 1;
        if (flags & 0x200) {
            if (frame->rx.mac.control.bits.more == 1 || frame->rx.mac.sequence.bits.fragment) {
                release = 0;
                MoveWlMessage(&buffers->events, &buffers->queues[WL_RX_FRAGMENTS],
                              (struct DriverMessage *)frame - 1);
                ScheduleWlTask(2, 9);
            }
        } else {
            switch (flags & 15) {
            case 8:
                if ((frame->rx.mac.control.value & 15) == 8) {
                    release = 0;
                    MoveWlMessage(&buffers->events, &buffers->queues[WL_RX_DATA],
                                  (struct DriverMessage *)frame - 1);
                    ScheduleWlTask(2, 6);
                }
                break;
            case 1:
                if (frame->rx.mac.control.value == 0x80)
                    ReceiveWlBeacon(frame);
                break;
            case 0:
                if (!(frame->rx.mac.control.value & 15)) {
                    release = 0;
                    MoveWlMessage(&buffers->events, &buffers->queues[WL_RX_MANAGEMENT],
                                  (struct DriverMessage *)frame - 1);
                    ScheduleWlTask(1, 7);
                }
                break;
            case 5:
                if ((frame->rx.mac.control.value & 0xe7ff) == 0xa4) {
                    release = 0;
                    MoveWlMessage(&buffers->events, &buffers->queues[WL_RX_MANAGEMENT],
                                  (struct DriverMessage *)frame - 1);
                    ScheduleWlTask(1, 7);
                }
                break;
            case 14:
            case 15:
                if ((frame->rx.mac.control.value & 0xe7bf) == 0x118)
                    ReceiveWlFrame118(frame);
                break;
            case 12:
                if ((frame->rx.mac.control.value & 0xe7ff) == 0x228) {
                    if (!WL_DEVICE->link.powerStateBit1)
                        POWER_STATE = 1;
                    WL_DEVICE->counters[28]++;
                    release = ReceiveWlFrame228(frame);
                }
                break;
            case 13:
                if ((frame->rx.mac.control.value & 0xe7ff) == 0x218) {
                    WL_DEVICE->counters[29]++;
                    release = ReceiveWlFrame218(frame);
                }
                break;
            }
        }
        if (release)
            FreeWlMessage(&buffers->events, (struct DriverMessage *)frame - 1);
        if (WL_DEVICE->rxOptions & 1) {
            unsigned i;
            for (i = 0; i < 7; i++) {
                if (p >= RX_END)
                    p = (u16 *)((u8 *)p - WL_DEVICE->link.rxRingBytes);
                *p++ = 0xffff;
            }
        }
    }
}

#undef buffers
#undef rxState
#undef CallWlRxError

struct WlRxFrame *ReadWlFrame(const u16 *src, unsigned length);
