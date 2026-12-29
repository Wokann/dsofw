#include "wl_elements.h"

u8 ReadWlByte(const u8 *address);

/* The caller seeds the filter flags. Retained elements include their ID and length.
 * 调用方预置筛选标志，保存的元素指针包含编号和长度。 */
void ParseWlElements(struct WlElements *elements)
{
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    #define ELEMENT_LINK (WL_DEVICE->link)
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    struct WlLink *link = &WL_DEVICE->link;
#define ELEMENT_LINK (*link)
#endif
    const u8 *p = elements->start;
    int remaining;
    unsigned id, length;

    elements->channel = ELEMENT_LINK.channel;
    if (elements->present & WL_ALLOW_EMPTY_SSID)
        elements->matches |= WL_MATCH_SSID;
    remaining = elements->length;
    while (remaining > 0) {
        id = ReadWlByte(p++);
        length = ReadWlByte(p++);
        switch (id) {
        case 0: /* SSID / 网络名称 */
            if (length <= 32) {
                elements->present |= WL_MATCH_SSID;
                elements->ssid = p - 2;
                if (!length && (elements->present & WL_ALLOW_EMPTY_SSID)) {
                    elements->matches |= WL_MATCH_SSID;
                } else {
                    elements->matches &= ~WL_MATCH_SSID;
                    if (MatchWlSsid((u16)length, p))
                        elements->matches |= WL_MATCH_SSID;
                }
            } else {
                elements->present &= ~WL_MATCH_SSID;
                elements->ssid = 0;
            }
            break;
        case 3: /* DS parameter set / 信道参数 */
            if (length >= 1) {
                elements->present |= WL_MATCH_CHANNEL;
                elements->channel = ReadWlByte(p);
                if (elements->channel == WL_DEVICE->management.mlme.request->data[29])
                    elements->matches |= WL_MATCH_CHANNEL;
                else
                    elements->matches &= ~WL_MATCH_CHANNEL;
            }
            break;
        case 1: /* Supported rates / 支持速率 */
            if (length >= 1) {
                elements->present |= WL_MATCH_RATES;
                DecodeWlRates(p - 2, &elements->rates);
                if (!(elements->rates.basic & ~(ELEMENT_LINK.rates.basic | ELEMENT_LINK.rates.supported))
                    && (ELEMENT_LINK.rates.basic & (elements->rates.basic | elements->rates.supported)) == ELEMENT_LINK.rates.basic)
                    elements->matches |= WL_MATCH_RATES;
                else
                    elements->matches &= ~WL_MATCH_RATES;
            }
            break;
        case 5:
            if (length >= 3) {
                elements->present |= WL_HAS_TIM;
                elements->tim = p - 2;
            }
            break;
        case 4:
            if (length >= 6) {
                elements->present |= WL_HAS_CF;
                elements->cf = p - 2;
            }
            break;
        case 221: /* Nintendo vendor element / 任天堂厂商信息 */
            if (length >= 8 && ReadWlByte(p) == 0 && ReadWlByte(p + 1) == 9
                && ReadWlByte(p + 2) == 0xbf && ReadWlByte(p + 3) == 0) {
                elements->present |= WL_HAS_VENDOR;
                elements->vendor = p - 2;
            }
            break;
        }
        p += length;
        remaining -= length + 2;
    }
    if ((elements->present & WL_MATCH_BSSID) && ((ELEMENT_LINK.bssid[0] & 1) || (elements->flags & 0x8000)))
        elements->matches |= WL_MATCH_BSSID;
    if (elements->present & (WL_MATCH_BSS_TYPE | WL_MATCH_PRIVACY)) {
        if ((elements->capability & 3) == (ELEMENT_LINK.capability & 3))
            elements->matches |= WL_MATCH_BSS_TYPE;
        if ((elements->capability & 0x10) == (ELEMENT_LINK.capability & 0x10))
            elements->matches |= WL_MATCH_PRIVACY;
    }
}
#undef ELEMENT_LINK
