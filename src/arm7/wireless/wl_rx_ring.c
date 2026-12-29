#include "wl_fragment.h"

#define RX_CURSOR (*(volatile u16 *)0x0480805a)
#define RX_BASE ((u16 *)0x04804000)
#define RX_END ((u16 *)0x04805f60)
#define POWER_STATE (*(volatile u16 *)0x0480803c)

#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    #define StartWlTx StartWlTxFromRing
    #define StartWlGroupTx StartWlGroupTxFromRing
#endif
void StartWlTx(int channel);
void StartWlGroupTx(void);
void DrainWlRxRing(void);
struct WlRxFrame *ReadWlFrame(const u16 *src, unsigned length);
void ReceiveWlBeacon(struct WlRxFrame *frame);
void ReceiveWlFrame118(struct WlRxFrame *frame);
int ReceiveWlFrame228(struct WlRxFrame *frame);
int ReceiveWlFrame218(struct WlRxFrame *frame);

#if FW_REGION == INTL && FW_INTL_VERSION < 3
    #define CallWlRxError FlagWlError
    #define buffers (&WL_DEVICE->buffers)
    #define rxState (&WL_DEVICE->rx)
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    void CallWlRxError(u16 flags);

    /* Both the IRQ handler and the receiver read fields across the ring boundary.
     * 中断和接收任务读取跨界字段时共用同一回绕规则。 */
    u16 *WrapWlRxAddress(u16 *p);
#endif

void DrainWlRxRing(void)
{
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    unsigned processed = 0;

    for (; ; processed++) {
        unsigned cursor = RX_CURSOR;
        u16 *p;
        u16 *word;
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    struct WlRxState *rxState = &WL_DEVICE->rx;
    struct WlBuffers *buffers = &WL_DEVICE->buffers;
    unsigned processed = 0;
    int release;

    for (; ; processed++) {
        unsigned cursor = RX_CURSOR;
        u16 *p;
#endif

        unsigned next, length, flags;
        struct WlRxFrame *frame;
    #if FW_REGION == INTL && FW_INTL_VERSION < 3
        int release;
    #endif

        if (cursor == rxState->rxEnd)
            break;
        p = RX_BASE + cursor;
        /* The next cursor and length can wrap independently.
         * 下一条记录的游标和长度字段可能分别跨过环形缓冲区末尾。 */
    #if FW_REGION == INTL && FW_INTL_VERSION < 3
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
    #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
        next = *WrapWlRxAddress(p + 1);
        if (((volatile u16 *)RX_BASE)[cursor] == 0xffff) {
            RX_CURSOR = next;
            continue;
        }
        length = *WrapWlRxAddress(p + 4);
    #endif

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
                #if FW_REGION == INTL && FW_INTL_VERSION < 3
                    WL_DEVICE->counters[28]++;
                #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
                    WL_DEVICE->counters[28] = (int)WL_DEVICE->counters[28] + 1u;
                #endif
                    release = ReceiveWlFrame228(frame);
                }
                break;
            case 13:
                if ((frame->rx.mac.control.value & 0xe7ff) == 0x218) {
                #if FW_REGION == INTL && FW_INTL_VERSION < 3
                    WL_DEVICE->counters[29]++;
                #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
                    WL_DEVICE->counters[29] = (int)WL_DEVICE->counters[29] + 1u;
                #endif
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

#if FW_REGION == INTL && FW_INTL_VERSION < 3
    #undef buffers
    #undef rxState
    #undef CallWlRxError
#endif

struct WlRxFrame *ReadWlFrame(const u16 *src, unsigned length);
