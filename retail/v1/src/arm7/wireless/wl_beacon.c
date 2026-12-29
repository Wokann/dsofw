#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    #define ReceiveWlBeacon HandleWlBeacon
#endif

#include "wl_task_call.h"
#include "wl_elements.h"
#include "wl_registers.h"

#define WL_CONTENT_FREE (*(volatile u16 *)0x0480810c)
#define WL_ADJUSTED_TIME (*(volatile u16 *)0x0380fff0)
#define WL_REG_048 (*(volatile u16 *)0x04808048)
#define WL_POWER_TX (*(volatile u16 *)0x04808038)
#define WL_POST_BEACON (*(volatile u16 *)0x04808134)

void ClearWlBeaconElements(u32 value, void *dst, u32 size);
void CopyWlOddGameInfo(const u8 *src, u8 *dst, u32 size);
void CopyWlEvenGameInfo(const u8 *src, u8 *dst, u32 size);
u64 DivideWlBeaconTime(u64 time, u64 period);
u64 MultiplyWlBeaconTime(u64 time, u64 period);
u32 LockWlBeaconClock(void);
void UnlockWlBeaconClock(u32 state);
u8 ReadWlByte(const u8 *address);
int SetWlChannel(unsigned channel, int change);
int SetWlBeaconInterval(u16 interval);
int SetWlDtimPeriod(u16 period);
int SetWlPostBeacon(u16 value, int joining);
int SetWlPowerState(unsigned state);
void SendWlPsPoll(void);
int ReportWlBeacon(struct WlRxFrame *frame);

union WlBeaconTime {
    u64 value;
    u16 parts[4];
};

#define BEACON_SSID_REJECTED(e) (!((e).present & WL_MATCH_SSID) || !((e).matches & WL_MATCH_SSID))

void ReceiveWlBeacon(struct WlRxFrame *frame)
{
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    #define BEACON_LINK (WL_DEVICE->link)
    #define BEACON_MLME (WL_DEVICE->management.mlme)
    #define BEACON_BUFFERS (WL_DEVICE->buffers)
    #define BEACON_SETTINGS (WL_DEVICE->settings)
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    struct WlLink *link = &WL_DEVICE->link;
    struct WlMlmeWork *mlme = &WL_DEVICE->management.mlme;
    struct WlSettings *settings = &WL_DEVICE->settings;
    struct WlBuffers *buffers = &WL_DEVICE->buffers;
#define BEACON_LINK (*link)
#define BEACON_MLME (*mlme)
#define BEACON_BUFFERS (*buffers)
#define BEACON_SETTINGS (*settings)
#endif
    struct WlElements elements;
    const struct WlBeaconInfo *body;

#if FW_REGION == INTL && FW_INTL_VERSION < 3
    struct WlLink *link;
    unsigned peer, length;
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    u16 length;
    unsigned peer;
#endif

    u64 beacon;
    union WlBeaconTime first, second;
    u64 period;
    unsigned irq, elapsed;

    WL_DEVICE->counters[WL_RX_BEACON_COUNT]++;
    peer = GetOrCreateWlPeer(frame->rx.mac.addr2);
    frame->peer = peer;
    if (peer == 0xff)
        return;
    SetWlPeerSignal((u16)peer, frame->rx.signal);
    body = (const struct WlBeaconInfo *)frame->rx.data;
    length = frame->bodyLength;
    if (length <= sizeof(*body))
        return;
    {
        volatile u32 zero = 0;
        ClearWlBeaconElements(zero, &elements, sizeof(elements));
    }
    elements.start = (const u8 *)(body + 1);
    elements.length = length - sizeof(*body);
    elements.matches = WL_MATCH_CHANNEL;
    if (!BEACON_LINK.ssidLength)
        elements.matches |= WL_MATCH_SSID;
    elements.present = WL_MATCH_BSSID | WL_MATCH_BSS_TYPE | WL_MATCH_PRIVACY;
    elements.flags = frame->rx.flags;
    elements.capability = body->capability;
    ParseWlElements(&elements);
    if (elements.cf && (frame->rx.mac.duration & 0x8000))
        WL_CONTENT_FREE = ReadWlByte(elements.cf + 6) + (ReadWlByte(elements.cf + 7) << 8);

    /* Passive scans reuse the parsed elements when appending a scan result.
     * 被动扫描复用已解析的信息元素，写入扫描结果。 */
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    link = &WL_DEVICE->link;
    if (WL_DEVICE->management.scan.state == WL_SCAN_WAIT && WL_DEVICE->management.scan.request->params.passive == 1) {
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    if (mlme->state == WL_SCAN_WAIT && ((struct DriverScanRequest *)mlme->request)->params.passive == 1) {
#endif
        if ((elements.matches & (WL_MATCH_BSSID | WL_MATCH_SSID)) == (WL_MATCH_BSSID | WL_MATCH_SSID))
            ReceiveWlProbeResponse(frame, &elements);
    } else if ((elements.matches & WL_MATCH_BSSID) &&
               !((elements.present & WL_MATCH_SSID) && BEACON_SSID_REJECTED(elements))) {
        /* A matching beacon completes the pending join, including rejected joins.
         * 收到匹配的信标后，向加入任务报告成功或拒绝原因。 */
        if (BEACON_MLME.state == 0x21) {
            CancelWlTimeout();
            if ((elements.matches & (WL_MATCH_BSS_TYPE | WL_MATCH_PRIVACY)) != (WL_MATCH_BSS_TYPE | WL_MATCH_PRIVACY)) {
                BEACON_MLME.result = 12;
                BEACON_MLME.status = 10;
            } else if (!(elements.matches & WL_MATCH_RATES)) {
                BEACON_MLME.result = 12;
                BEACON_MLME.status = 18;
            } else if (((struct WlBeaconFrame *)frame)->info.interval > 1000) {
                BEACON_MLME.result = 12;
                BEACON_MLME.status = 1;
            } else {
                BEACON_MLME.result = 0;
                if ((elements.present & WL_MATCH_CHANNEL) && !(elements.matches & WL_MATCH_CHANNEL))
                    SetWlChannel(elements.channel, 0);
            #if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
                SetWlPeerRates(peer, elements.rates.supported);
            #endif
                if (link->mode == 2) {
                    if (elements.vendor) {
                        SetWlPostBeacon(ReadWlByte(elements.vendor + 6) + (ReadWlByte(elements.vendor + 7) << 8), 1);
                        WL_ADJUSTED_TIME = ReadWlByte(elements.vendor + 8) + (ReadWlByte(elements.vendor + 9) << 8);
                    } else {
                        SetWlPostBeacon(0xffff, 1);
                        WL_ADJUSTED_TIME = 0;
                    }
                }
                SetWlDtimPeriod(ReadWlByte(elements.tim + 3));
                link->dtimCount = ReadWlByte(elements.tim + 2);
                SetWlBeaconInterval(((struct WlBeaconFrame *)frame)->info.interval);
                link->busy = 1;
                link->syncBeacon = 1;
                if (link->mode == 2)
                    WL_REG_048 = 3;
                WL_POWER_TX |= 1;
            }
            CopyWlAddress(&BEACON_MLME.reply->data[1], frame->rx.mac.addr2);
            BEACON_MLME.state = 0x25;
            ScheduleWlTask(2, 1);
        }

        switch (link->mode) {
    #if FW_REGION == INTL && FW_INTL_VERSION < 3
        case 1:
            break;
    #endif
        case 2:
            if (elements.vendor) {
                SetWlPostBeacon(ReadWlByte(elements.vendor + 6) + (ReadWlByte(elements.vendor + 7) << 8), 0);
                WL_ADJUSTED_TIME = ReadWlByte(elements.vendor + 8) + (ReadWlByte(elements.vendor + 9) << 8);
                link->gameInfoSize = ReadWlByte(elements.vendor + 1) - 8;
                if (link->gameInfoSize) {
                    /* Copy on a halfword boundary. The event sender skips the leading byte if needed.
                     * 按半字边界复制，发送事件时按标志跳过多出的首字节。 */
                    if ((u32)elements.vendor & 1) {
                        CopyWlOddGameInfo(elements.vendor + 9, link->gameInfo, link->gameInfoSize + 2);
                        link->gameInfoFlags = 1;
                    } else {
                        CopyWlEvenGameInfo(elements.vendor + 10, link->gameInfo, link->gameInfoSize + 1);
                        link->gameInfoFlags = 0;
                    }
                }
            }
            /* fall through */
        case 3:
            link->missedBeacons = 0;
        #if FW_REGION == INTL && FW_INTL_VERSION < 3
            WL_DEVICE->settings.peers[peer].lifetime = WL_DEVICE->settings.peers[peer].lifetimeLimit;
        #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
            RefreshWlPeerLifetime(peer);
        #endif
            /* Schedule the next beacon boundary in microseconds. The interval is in 1024 us units.
             * 信标间隔以 1024 微秒为单位，比较寄存器指向下一个周期边界。 */
            beacon = *(u64 *)frame->rx.data;
            period = (unsigned)BEACON_LINK.beaconInterval << 10;
            beacon = DivideWlBeaconTime(beacon, period);
            beacon++;
            beacon = MultiplyWlBeaconTime(beacon, period);
            WL_US_COMPARE(3) = ((u16 *)&beacon)[3];
            WL_US_COMPARE(2) = ((u16 *)&beacon)[2];
            WL_US_COMPARE(1) = ((u16 *)&beacon)[1];
            WL_US_COMPARE(0) = ((u16 *)&beacon)[0] | 1;
        #if FW_REGION == INTL && FW_INTL_VERSION < 3
            if (link->syncBeacon) {
        #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
            if (link->mode == 2 && link->syncBeacon) {
        #endif
                beacon -= period;
                irq = LockWlBeaconClock();
                first.parts[0] = WL_US_COUNT(0);
                first.parts[1] = WL_US_COUNT(1);
                first.parts[2] = WL_US_COUNT(2);
                first.parts[3] = WL_US_COUNT(3);
                second.parts[0] = WL_US_COUNT(0);
                second.parts[1] = WL_US_COUNT(1);
                second.parts[2] = WL_US_COUNT(2);
                second.parts[3] = WL_US_COUNT(3);
                UnlockWlBeaconClock(irq);
                /* Use the second sample if the low halfword wrapped or stayed unchanged.
                 * 低半字回绕或未变时采用第二次读数。 */
                if (first.parts[0] < second.parts[0])
                    elapsed = (first.value - beacon) >> 10;
                else
                    elapsed = (second.value - beacon) >> 10;
                if (elapsed < BEACON_SETTINGS.postBeacon)
                    WL_POST_BEACON = BEACON_SETTINGS.postBeacon - elapsed;
                else
                    WL_POST_BEACON = 0;
            }
            if (BEACON_LINK.state == WL_ACTIVE && elements.tim && BEACON_LINK.powerSave == 1) {
                unsigned count = ReadWlByte(elements.tim + 2);
                unsigned offset, start, end;

                if (link->dtimCount != count)
                    link->dtimCount = count;
                link->pendingTraffic = 0;
                if (!count && (ReadWlByte(elements.tim + 4) & 1))
                    link->pendingTraffic |= 1;
                /* The partial TIM bitmap starts at an even byte offset.
                 * TIM 局部位图的起点按偶数字节偏移编码。 */
                offset = ReadWlByte(elements.tim + 4) & 0xfe;
                start = offset << 3;
                end = (offset + ReadWlByte(elements.tim + 1) - 3) << 3;
                if (start <= link->associationId && link->associationId <= end) {
                    unsigned bit = link->associationId - start;
                    if (ReadWlByte(elements.tim + 5 + (bit >> 3)) & (1 << (bit & 7))) {
                        link->pendingTraffic |= 2;
                        SendWlPsPoll();
                    }
                }
                if (!BEACON_BUFFERS.queues[0].count && !BEACON_BUFFERS.queues[1].count && !link->pendingTraffic)
                    SetWlPowerState(1);
            }
            break;
        }
        if (BEACON_SETTINGS.reportBeacons)
            ReportWlBeacon(frame);
    }

    if (elements.ssid)
        RecordWlBeacon(elements.channel, (struct WlBeaconFrame *)frame, elements.ssid);
}
#undef BEACON_LINK
#undef BEACON_MLME
#undef BEACON_BUFFERS
#undef BEACON_SETTINGS
