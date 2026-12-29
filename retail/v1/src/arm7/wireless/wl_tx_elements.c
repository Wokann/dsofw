#include "wl_frame.h"

extern const u16 WlRates[16];
u8 ReadWlByte(const u8 *address);

unsigned AppendWlSsid(u8 *dst)
{
    #define TX_LINK (WL_DEVICE->link)
    unsigned n = 0;
    #define SSID_LENGTH TX_LINK.ssidLength
    unsigned i;
    WriteWlByte(dst, 0);
    WriteWlByte(dst + 1, SSID_LENGTH);
    n += 2;
    for (i = 0; i < SSID_LENGTH; i++) {
        WriteWlByte(dst + n, ReadWlByte(TX_LINK.ssid + i));
        n++;
    }
    return n;
#undef TX_LINK
#undef SSID_LENGTH
}

unsigned AppendWlRates(u8 *dst)
{
    #define TX_LINK (WL_DEVICE->link)
    unsigned n = 0;
    unsigned i;
    WriteWlByte(dst, 1);
    n += 2;
    for (i = 0; i < 16; i++) {
        if (TX_LINK.rates.supported & (1 << i)) {
            if (TX_LINK.rates.basic & (1 << i))
                WriteWlByte(dst + n, WlRates[i] | 0x80);
            else
                WriteWlByte(dst + n, WlRates[i]);
            n++;
        }
    }
    WriteWlByte(dst + 1, n - 2);
    return n;
#undef TX_LINK
}

unsigned AppendWlChannel(u8 *dst)
{
    WriteWlByte(dst, 3);
    WriteWlByte(dst + 1, 1);
    WriteWlByte(dst + 2, WL_DEVICE->link.channel);
    return 3;
}

unsigned AppendWlVendor(u8 *dst)
{
    #define TX_LINK (WL_DEVICE->link)
    #define TX_SETTINGS (WL_DEVICE->settings)
    unsigned n = 0;
    unsigned time;
    unsigned i;
    const u8 *src;

    /* The vendor element starts with 00-09-BF and includes the beacon timing.
     * 厂商信息元素以 00-09-BF 开头，内含信标计时信息。 */
    WriteWlByte(dst, 0xdd);
    WriteWlByte(dst + 1, WL_DEVICE->link.gameInfoSize + 8);
    WriteWlByte(dst + 2, 0);
    WriteWlByte(dst + 3, 9);
    WriteWlByte(dst + 4, 0xbf);
    WriteWlByte(dst + 5, 0);
    WriteWlByte(dst + 6, TX_SETTINGS.postBeacon);
    WriteWlByte(dst + 7, TX_SETTINGS.postBeacon >> 8);
    time = WL_TIME;
    WriteWlByte(dst + 8, time);
    WriteWlByte(dst + 9, time >> 8);
    n += 10;
    if (TX_LINK.gameInfoSize) {
        src = TX_LINK.gameInfo;
        if (TX_LINK.gameInfoFlags & 1)
            src++;
        for (i = 0; i < TX_LINK.gameInfoSize; i++) {
            WriteWlByte(dst + n, ReadWlByte(src));
            n++;
            src++;
        }
    }
    return n;
#undef TX_LINK
#undef TX_SETTINGS
}
