#include "wl_elements.h"

u8 ReadWlByte(const u8 *address);

/* WlRateIndex[rate - 1] gives the bit in WlRates, or 0xff for an unknown rate.
 * 速率值减一作为下标，表项是 WlRates 的位号，0xff 表示未知。 */

/* A set mask bit ignores the corresponding bit in the network name.
 * 掩码置位的比特不参与网络名称比较。 */
int MatchWlSsid(u16 length, const u8 *ssid)
{
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    #define SSID_LINK (WL_DEVICE->link)
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    struct WlLink *link = &WL_DEVICE->link;
#define SSID_LINK (*link)
#endif
    unsigned i;
    const u8 *target, *mask;

    if (length > 32)
        return 0;
    if (!SSID_LINK.ssidLength)
        return 1;
    if (length != SSID_LINK.ssidLength)
        return 0;
    target = SSID_LINK.ssid;
    mask = SSID_LINK.ssidMask;
    for (i = 0; i < length; i++) {
        unsigned ignored, value, expected;

        ignored = ReadWlByte(mask);
        mask++;
        value = ReadWlByte(ssid);
        ssid++;
        expected = ReadWlByte(target);
        target++;

        value |= ignored;
        expected |= ignored;
        if (value != expected)
            return 0;
    }
    return 1;
}
#undef SSID_LINK

/* Bit 15 marks an unknown rate. Bit 7 of each input byte marks a basic rate.
 * 结果的第 15 位代表未知速率，输入字节的第 7 位表示基本速率。 */

/* Transmit rate in units of 100 kbit/s. / 发送速率以 100 kbit/s 为单位。 */
