#include "wl_task_call.h"
#include "wl_elements.h"

extern const u16 WlNullAddress[3];
u8 ReadWlByte(const u8 *address);
void WriteWlByte(u8 *address, u8 value);
void ClearWlScanHeader(u16 value, void *dst, u32 size);
void ClearWlScanElements(u32 value, void *dst, u32 size);

void ReceiveWlProbeResponse(struct WlRxFrame *frame, struct WlElements *elements)
{
    struct WlScanWork *scan = &WL_DEVICE->management.scan;
    struct DriverScanReply *reply;
    const struct WlBeaconInfo *body;
    u16 length;
    struct ScanHeader *entry;

#if FW_REGION == INTL && FW_INTL_VERSION < 3
    unsigned i;
    const u16 *known;
    unsigned count;
    struct WlElements parsed;

    if (scan->state != WL_SCAN_WAIT)
        return;
    reply = WL_DEVICE->management.scan.reply;
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    unsigned i;
    unsigned gameByte;
    const u16 *known;
    unsigned record;
    struct WlElements parsed;

    if (scan->state != WL_SCAN_WAIT)
        return;
    reply = scan->reply;
#endif

    body = (const struct WlBeaconInfo *)frame->rx.data;
    /* Known BSSIDs set a bit in the reply instead of adding a record.
     * 已知 BSSID 只在回复位图中置位，不追加记录。 */
    known = scan->request->params.knownBssid[0];

#if FW_REGION == INTL && FW_INTL_VERSION < 3
    for (i = 0, count = scan->request->params.knownCount; i < count; i++) {
        if (known[2] == frame->rx.mac.addr3[2] && known[1] == frame->rx.mac.addr3[1]
            && known[0] == frame->rx.mac.addr3[0]) {
            scan->reply->knownMask |= 1 << i;
            return;
        }
        known += 3;
    }
    entry = &reply->header;
    for (i = 0; i < reply->count; i++) {
        if (frame->rx.mac.addr3[2] == entry->bssid[2] && frame->rx.mac.addr3[1] == entry->bssid[1]
            && frame->rx.mac.addr3[0] == entry->bssid[0])
            return;
        entry = (struct ScanHeader *)((u16 *)entry + entry->length);
    }
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    for (i = 0; i < scan->request->params.knownCount; i++) {
        if (WlAddressesEqual(known, frame->rx.mac.addr3)) {
            reply->knownMask |= 1 << i;
            return;
        }
        known += 3;
    }
    entry = &reply->header;
    for (record = 0; record < reply->count; record++) {
        if (WlAddressesEqual(frame->rx.mac.addr3, entry->bssid))
            return;
        entry = (struct ScanHeader *)((u16 *)entry + entry->length);
    }
#endif
    {
        volatile u16 zero = 0;
        ClearWlScanHeader(zero, entry, sizeof(*entry) + 4);
    }
    length = frame->bodyLength;
    if (length <= sizeof(*body))
        return;
    /* The beacon handler supplies parsed elements. A probe response carries its own.
     * 信标路径传入已解析的元素，探测响应则在这里解析。 */
    if (!elements) {
        volatile u32 zero = 0;
        ClearWlScanElements(zero, &parsed, sizeof(parsed));
        parsed.start = (const u8 *)(body + 1);
        parsed.length = length - sizeof(*body);
        parsed.matches = WL_MATCH_SSID | WL_MATCH_CHANNEL;
        parsed.present = WL_MATCH_BSSID | WL_MATCH_BSS_TYPE | WL_MATCH_PRIVACY;
        parsed.flags = frame->rx.flags;
        parsed.capability = body->capability;
        ParseWlElements(&parsed);
        elements = &parsed;
    }
    /* The vendor element has eight bytes before the game information.
     * 厂商元素的正文前八字节不计入游戏信息。 */
    if (elements->vendor)
        entry->gameInfoSize = ReadWlByte(elements->vendor + 1) - 8;
    if ((elements->matches & WL_MATCH_SSID) == 1
        && WL_DEVICE->management.scan.remainingWords >= ((entry->gameInfoSize + sizeof(*entry) + 1) >> 1)) {
        entry->capability = body->capability;
        CopyWlAddress(entry->bssid, frame->rx.mac.addr3);
        entry->beaconInterval = body->interval;
        entry->signal = frame->rx.signal & 0xff;
        if (elements->vendor) {
        #if FW_REGION == INTL && FW_INTL_VERSION < 3
            for (i = 0; i < entry->gameInfoSize; i++)
                WriteWlByte((u8 *)(entry + 1) + i, ReadWlByte(elements->vendor + 10 + i));
        #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
            for (gameByte = 0; gameByte < entry->gameInfoSize; gameByte++)
                WriteWlByte((u8 *)(entry + 1) + gameByte, ReadWlByte(elements->vendor + 10 + gameByte));
        #endif
        }
        if (elements->ssid) {
            entry->ssidLength = ReadWlByte(elements->ssid + 1);
            for (i = 0; i < entry->ssidLength; i++)
                WriteWlByte((u8 *)entry->ssid + i, ReadWlByte(elements->ssid + 2 + i));
        } else {
            entry->ssidLength = 0;
            for (i = 0; i < sizeof(entry->ssid); i++)
                WriteWlByte((u8 *)entry->ssid + i, 0);
        }
        entry->basicRates = elements->rates.basic;
        entry->supportedRates = elements->rates.supported;
        entry->channel = elements->channel;
        if (elements->cf)
            entry->cfpPeriod = ReadWlByte(elements->cf + 3);
        if (elements->tim)
            entry->dtimPeriod = ReadWlByte(elements->tim + 3);
        entry->length = (entry->gameInfoSize + sizeof(*entry) + 1) >> 1;
        reply->words += entry->length;
        reply->count++;

    #if FW_REGION == INTL && FW_INTL_VERSION < 3
        WL_DEVICE->management.scan.remainingWords -= entry->length;
        if (WL_DEVICE->management.scan.remainingWords < sizeof(*entry) / 2) {
            CancelWlTimeout();
            WL_DEVICE->management.scan.state = WL_SCAN_FINISH;
            ScheduleWlTask(2, 0);
        }
    #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
        scan->remainingWords -= entry->length;
        if (scan->remainingWords < sizeof(*entry) / 2) {
            CancelWlTimeout();
            scan->state = WL_SCAN_FINISH;
            ScheduleWlTask(2, 0);
        }
    #endif
    } else {
        CopyWlAddress(entry->bssid, WlNullAddress);
    }
}
