#include "wl_irq.h"

#define WL_TX_TIM WL_REGISTER(0x084)

extern const u16 WlBroadcastAddress[3];
void CopyWlAddressTriple(u16 *dst, const u16 *a, const u16 *b, const u16 *c);
unsigned SelectWlTxRate(void);
unsigned AppendWlRates(u8 *dst);
void WriteWlTxData(volatile u16 *dst, const u16 *src, u32 bytes);
u8 ReadWlByte(const u8 *address);

struct BeaconBody {
    u32 timestamp[2];
    u16 interval, capability;
    u8 elements[];
};

#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
/* Read the length before the cursor. / 先读长度，再读当前位置。 */
static inline int HasBeaconByte(const volatile u16 *length, const volatile unsigned *index)
{
    unsigned limit = *length;
    return *index < limit;
}
#endif

void BuildWlBeacon(void)
{
    volatile u16 *frame = WL_DEVICE->tx.slots[6].frame;

#if FW_REGION == INTL && FW_INTL_VERSION < 3
    struct BeaconBody *body;
    u8 *p;
    unsigned i;
    unsigned time;
    u8 *src;
#define BEACON_LINK (WL_DEVICE->link)
#define BEACON_SETTINGS (WL_DEVICE->settings)
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    struct WlSettings *settings = &WL_DEVICE->settings;
    struct WlLink *link = &WL_DEVICE->link;
    struct BeaconBody *body;
    u8 *p;
    volatile struct {
        u8 *src;
        unsigned ssidIndex;
        unsigned time;
        unsigned shiftIndex;
        unsigned gameIndex;
        u8 *last;
    } work;
#define BEACON_LINK (*link)
#define BEACON_SETTINGS (*settings)
#endif

    frame[0] = 0;
    frame[1] = 0;
    frame[2] = 0;
    frame[3] = 0;
    frame[4] = SelectWlTxRate();
    frame[6] = 0x80;
    frame[7] = 0;
    CopyWlAddressTriple((u16 *)(frame + 8), WlBroadcastAddress, BEACON_SETTINGS.address, BEACON_SETTINGS.address);
    frame[17] = 0;
    body = (struct BeaconBody *)(frame + 18);
    body->timestamp[0] = 0;
    body->timestamp[1] = 0;
    body->interval = BEACON_LINK.beaconInterval;
    body->capability = BEACON_LINK.capability;
    p = body->elements;
    if (!BEACON_SETTINGS.omitBeaconSsid) {
        BEACON_LINK.ssidOffset = p - (u8 *)body;
        WriteWlByte(p++, 0);
        WriteWlByte(p++, BEACON_LINK.ssidLength);

    #if FW_REGION == INTL && FW_INTL_VERSION < 3
        for (i = 0; i < WL_DEVICE->link.ssidLength; i++) {
            WriteWlByte(p, ReadWlByte(WL_DEVICE->link.ssid + i));
            p++;
        }
        WriteWlByte(p + (-1 - i), i);
    #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
        for (work.ssidIndex = 0; HasBeaconByte(&link->ssidLength, &work.ssidIndex); work.ssidIndex++) {
            WriteWlByte(p, ReadWlByte(link->ssid + work.ssidIndex));
            p++;
        }
        int offset = -1;
        offset -= (int)work.ssidIndex;
        WriteWlByte(p + offset, work.ssidIndex);
    #endif
    } else {
        BEACON_LINK.ssidOffset = 0;
    }
    p += AppendWlRates(p);
    WriteWlByte(p++, 3);
    WriteWlByte(p++, 1);
    WriteWlByte(p++, BEACON_LINK.channel);
    BEACON_LINK.timOffset = p - (u8 *)body;
    WL_TX_TIM = BEACON_LINK.timOffset + 2;
    WriteWlByte(p++, 5);
    WriteWlByte(p++, 5);
    WriteWlByte(p++, 0);
    WriteWlByte(p++, BEACON_LINK.dtimPeriod);
    WriteWlByte(p++, 0);
    WriteWlByte(p++, 0);
    WriteWlByte(p++, 0);
    BEACON_LINK.vendorOffset = p - (u8 *)body;
    /* Record byte parity for subsequent halfword updates.
     * 记录厂商信息元素的起点奇偶性，供后续按半字更新。 */
    BEACON_LINK.gameInfoFlags = BEACON_LINK.vendorOffset & 1;
    WriteWlByte(p++, 0xdd);
    WriteWlByte(p++, BEACON_LINK.gameInfoSize + 8);
    WriteWlByte(p++, 0);
    WriteWlByte(p++, 9);
    WriteWlByte(p++, 0xbf);
    WriteWlByte(p++, 0);
    if (BEACON_LINK.powerSave == 1) {
        WriteWlByte(p++, BEACON_SETTINGS.postBeacon);
        WriteWlByte(p++, BEACON_SETTINGS.postBeacon >> 8);
    } else {
        WriteWlByte(p++, 0xff);
        WriteWlByte(p++, 0xff);
    }
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    time = WL_TIME;
    WriteWlByte(p++, time);
    WriteWlByte(p++, time >> 8);
    src = WL_DEVICE->link.gameInfo;
    for (i = 0; i < WL_DEVICE->link.gameInfoSize; i++) {
        WriteWlByte(p, ReadWlByte(src));
        p++;
        src++;
    }
    /* Shift backward from the end so the next copy can start on a halfword.
     * 从末尾向前复制，将缓存右移一字节，以便下次按半字写入。 */
    if (WL_DEVICE->link.gameInfoFlags) {
        u8 *last = WL_DEVICE->link.gameInfo + WL_DEVICE->link.gameInfoSize - 1;
        unsigned j;
        for (j = 0; j < WL_DEVICE->link.gameInfoSize; j++, last--)
            WriteWlByte(last + 1, ReadWlByte(last));
    }
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    work.time = WL_TIME;
    WriteWlByte(p++, work.time);
    WriteWlByte(p++, work.time >> 8);
    work.src = link->gameInfo;
    for (work.gameIndex = 0; work.gameIndex < link->gameInfoSize; work.gameIndex++) {
        WriteWlByte(p, ReadWlByte(work.src));
        p++;
        work.src++;
    }
    /* Shift backward from the end so the next copy can start on a halfword.
     * 从末尾向前复制，将缓存右移一字节，以便下次按半字写入。 */
    if (link->gameInfoFlags) {
        work.last = link->gameInfo + link->gameInfoSize - 1;
        for (work.shiftIndex = 0; HasBeaconByte(&link->gameInfoSize, &work.shiftIndex); work.shiftIndex++, work.last--)
            WriteWlByte(work.last + 1, ReadWlByte(work.last));
    }
#endif

    if (WL_DEVICE->rxOptions & 4) {
        volatile u16 *guard = (volatile u16 *)(((u32)p + 3) & ~3);
        guard[0] = 0xb6b8;
        guard[1] = 0x1d46;
    }
    BEACON_LINK.gameInfoChanged = 0;
    frame[5] = (u32)p + 28 - (u32)body;
}

#undef BEACON_LINK
#undef BEACON_SETTINGS

#if FW_REGION == INTL && FW_INTL_VERSION < 3
void UpdateWlBeaconGameInfo(void)
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
void RefreshWlBeaconGameInfo(void)
#endif
{
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    #define GAME_LINK (WL_DEVICE->link)
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    struct WlLink *link = &WL_DEVICE->link;
#define GAME_LINK (*link)
#endif
    u8 *vendor = (u8 *)(WL_DEVICE->tx.slots[6].frame + 18) + GAME_LINK.vendorOffset;
    unsigned length;

    if (GAME_LINK.gameInfoSize) {
        if (GAME_LINK.gameInfoFlags & 1) {
            /* The aligned copy covers the high time byte. Restore it afterward.
             * 对齐复制会覆盖时间高字节，复制后需重新写入。 */
            WriteWlTxData((u16 *)((u32)(vendor + 10) - 1), (const u16 *)GAME_LINK.gameInfo, GAME_LINK.gameInfoSize + 2);
            WriteWlByte(vendor + 9, WL_TIME >> 8);
        } else {
            WriteWlTxData((u16 *)(vendor + 10), (const u16 *)GAME_LINK.gameInfo, GAME_LINK.gameInfoSize + 1);
        }
    }
    length = GAME_LINK.vendorOffset + 38 + GAME_LINK.gameInfoSize;
    WL_DEVICE->tx.slots[6].frame[5] = length;
    WriteWlByte(vendor + 1, GAME_LINK.gameInfoSize + 8);
    if (WL_DEVICE->rxOptions & 4) {
        volatile u16 *guard = (volatile u16 *)(((u32)vendor + 13 + GAME_LINK.gameInfoSize) & ~3);
        guard[0] = 0xb6b8;
        guard[1] = 0x1d46;
    }
    GAME_LINK.gameInfoChanged = 0;
#undef GAME_LINK
}

