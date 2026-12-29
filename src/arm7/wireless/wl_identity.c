#include "wl_options.h"
#include "wl_registers.h"

#define WL_CONTROL_290 WL_REGISTER(0x290)

u8 ReadWlByte(const u8 *src);
void WriteWlByte(u8 *dst, u8 value);
void CopyWlAddress(u16 *dst, const u16 *src);

static inline void UpdateWlControl290(void)
{
    WL_CONTROL_290 = WL_DEVICE->settings.option5 ^ WL_DEVICE->settings.option3;
}

int SetWlOption3(unsigned enabled)
{
    if (enabled > 1)
        return 5;
    WL_DEVICE->settings.option3 = (u16)enabled;
    UpdateWlControl290();
    return 0;
}

int SetWlOptions45(unsigned mode, unsigned enabled)
{
    if (mode > 1 || enabled > 1)
        return 5;
    switch (mode) {
    case 0:
        WL_DEVICE->settings.option5 = (u16)enabled;
        break;
    case 1:
        if (WL_DEVICE->settings.configuredMode != 1)
            return 11;
        WL_DEVICE->settings.option5 = 0;
        break;
    }
    WL_DEVICE->settings.option4 = (u16)mode;
    UpdateWlControl290();
    return 0;
}

int SetWlBeaconReporting(unsigned enabled)
{
    if (enabled > 1)
        return 5;
    WL_DEVICE->settings.reportBeacons = (u16)enabled;
    return 0;
}

int SetWlBssid(const u16 *address)
{
    CopyWlAddress(WL_DEVICE->link.bssid, address);
    CopyWlAddress((u16 *)&WL_REGISTER(0x020), address);
    if (*address & 1)
        WL_RX_FILTER &= ~0x400;
    else
        WL_RX_FILTER |= 0x400;
    return 0;
}

int SetWlSsid(u16 length, const u16 *ssid)
{
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    #define linkState (&WL_DEVICE->link)
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    struct WlLink *linkState = &WL_DEVICE->link;
#endif
    const u8 *src = (const u8 *)ssid;
    u8 *dst;
    u32 i, update = 0;

    if (length > 32)
        return 5;
    if (linkState->state == WL_ACTIVE && WL_DEVICE->settings.configuredMode == 1) {
        if (linkState->ssidLength != length)
            return 6;
        if (linkState->ssidOffset)
            update = 1;
    }
    for (i = 0; i < length; i++) {
        WriteWlByte(&linkState->ssid[i], ReadWlByte(src));
        src++;
    }
    for (; i < 32; i++)
        WriteWlByte(&linkState->ssid[i], 0);
    linkState->ssidLength = length;
    if (update) {
        /* Keep the current beacon's SSID element the same length.
         * 在当前信标内原位更新 SSID，跳过元素编号和长度。 */
        dst = (u8 *)WL_DEVICE->tx.slots[6].frame + 36 + 2 + linkState->ssidOffset;
        for (i = 0; i < length; i++)
            WriteWlByte(&dst[i], ReadWlByte(&linkState->ssid[i]));
    }
    return 0;
#undef linkState
}
