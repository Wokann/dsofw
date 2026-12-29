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

void BuildWlBeacon(void)
{
    volatile u16 *frame = WL_DEVICE->tx.slots[6].frame;

    struct BeaconBody *body;
    u8 *p;
    unsigned i;
    unsigned time;
    u8 *src;
#define BEACON_LINK (WL_DEVICE->link)
#define BEACON_SETTINGS (WL_DEVICE->settings)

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

        for (i = 0; i < WL_DEVICE->link.ssidLength; i++) {
            WriteWlByte(p, ReadWlByte(WL_DEVICE->link.ssid + i));
            p++;
        }
        WriteWlByte(p + (-1 - i), i);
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

void UpdateWlBeaconGameInfo(void)
{
    #define GAME_LINK (WL_DEVICE->link)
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
