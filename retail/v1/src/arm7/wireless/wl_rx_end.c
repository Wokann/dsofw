#include "wl_irq.h"

void OnWlRxEnd(void)
{
    WL_IF = 1;
    for (;;) {
        u32 write;
        u32 stamp, next;
        u32 length;
        volatile u16 *flags, *link, *time, *size;
        u16 cursor;

        cursor = WL_DEVICE->rx.rxEnd;

        write = WL_RX_WRITE;
        if (cursor == write)
            break;
        {
            /* Use the second timestamp only if the low half wrapped.
             * 低半字回绕时才采用第二次读取的时间。 */
            u32 lo = WL_US_LOW;
            u32 hi = WL_US_HIGH;
            u32 lo2 = WL_US_LOW;
            u32 hi2 = WL_US_HIGH;
            if (lo > lo2)
                stamp = (lo2 >> 4) | (hi2 << 12);
            else
                stamp = (lo >> 4) | (hi << 12);
        }

        /* The next cursor, timestamp and length can wrap independently.
         * 下一条记录的游标、时间戳和长度字段可能分别跨过环形缓冲区末尾。 */
        flags = WL_RAM + cursor;

        link = flags + 1;
        if (link >= WL_RING_END)
            link = (volatile u16 *)((u32)link - WL_DEVICE->link.rxRingBytes);
        time = link + 1;
        if (time >= WL_RING_END)
            time = (volatile u16 *)((u32)time - WL_DEVICE->link.rxRingBytes);
        size = time + 2;
        if (size >= WL_RING_END)
            size = (volatile u16 *)((u32)size - WL_DEVICE->link.rxRingBytes);

        *flags |= (*link << 1) & 0x400;
        *time = stamp;
        length = *size;
        /* Align the 12-byte header and body to four bytes, then count halfwords.
         * 12 字节头与正文合计按 4 字节对齐，再换算为半字游标。 */
        next = ((length + cursor * 2 + 15) >> 2) << 1;
        if (next >= 0xfb0)
            next -= (u32)WL_DEVICE->link.rxRingBytes >> 1;
        if (length > 0x92c) {
            *flags = 0xffff;
            next = write;
            WL_DEVICE->link.rxErrors++;
        } else if ((WL_DEVICE->rxOptions & 1) && next != write) {
            volatile u16 *p = WL_RAM + next;
            u32 other = *p;
            u32 rate;
            if (p < WL_RING_END - 3)
                rate = (u16)(p[3] & 255);
            else
                rate = ((volatile u16 *)((u32)p - WL_DEVICE->link.rxRingBytes))[3];
            if ((other & 0x7c00) || (rate != 10 && rate != 20) || length > 0xfff) {
                WL_DEVICE->link.rxErrors++;
                *flags = 0xffff;
                WL_DEVICE->rx.rxEnd = write;
                *link = write;
                break;
            }
        }
        if ((*flags & 15) == 12 && !CheckWlReplies())
            WL_DEVICE->counters[WL_REPLY_COUNT]++;
        WL_DEVICE->rx.rxEnd = next;
        *link = next;
    }

    if (WL_DEVICE->rxOptions & 1) {
        u32 before = WL_RX_WRITE;
        if (CheckWlReplies() && before == WL_RX_WRITE)
            FlagWlError(0x20);
    }
    if (WL_RX_READ != WL_RX_WRITE)
        ScheduleWlTask(0, 15);
}
