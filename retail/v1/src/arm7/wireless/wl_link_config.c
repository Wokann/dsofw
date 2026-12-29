#include "wl_device.h"
#include "wl_registers.h"

#define WL_PREAMBLE (*(volatile u16 *)0x048080bc)
#define WL_POST_BEACON (*(volatile u16 *)0x04808134)

void WriteWlByte(u8 *dst, u8 value);
void UpdateWlRateTiming(void);

int SetWlBeaconLossLimit(unsigned limit)
{
    if (limit > 255)
        return 5;
    WL_DEVICE->link.missedBeacons = 0;
    WL_DEVICE->link.beaconLossLimit = limit;
    return 0;
}

int SetWlPostBeacon(u16 value, int joining)
{
    u8 *vendor;

    if (value < 10)
        return 5;
    WL_DEVICE->settings.postBeacon = value;
    if (joining)
        WL_POST_BEACON = value;
    /* Patch the vendor field of the current beacon as well.
     * 同步更新发送缓冲区中的信标厂商字段。 */
    if (WL_DEVICE->tx.slots[6].active) {
        vendor = (u8 *)WL_DEVICE->tx.slots[6].frame + 36 + WL_DEVICE->link.vendorOffset;
        vendor = (u8 *)((u32)vendor + 6);
        if (WL_DEVICE->link.powerSave == 1) {
            WriteWlByte(vendor, value);
            WriteWlByte(vendor + 1, value >> 8);
        } else {
            WriteWlByte(vendor, 0xff);
            WriteWlByte(vendor + 1, 0xff);
        }
    }
    return 0;
}


int SetWlSsidMask(const u16 *mask)
{
    unsigned i;
    u16 *dst = (u16 *)WL_DEVICE->link.ssidMask;

    for (i = 0; i < 16; i++) {
        *dst++ = *mask++;
    }
    return 0;
}

int SetWlShortPreamble(u16 enabled)
{
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    if (enabled > 1)
        return 5;
    WL_DEVICE->settings.shortPreamble = enabled;
    if (!enabled)
        WL_DEVICE->link.capability &= ~0x20;
    else
        WL_DEVICE->link.capability |= 0x20;
    /* The beacon capability field follows 36 bytes of headers and the 10-byte timing fields.
     * 信标能力字段位于 36 字节头部和 10 字节时间字段之后。 */
    if (WL_DEVICE->link.state == WL_ACTIVE && WL_DEVICE->settings.configuredMode == 1)
        WL_DEVICE->tx.slots[6].frame[23] = WL_DEVICE->link.capability;
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    struct WlLink *link = &WL_DEVICE->link;

    if (enabled > 1)
        return 5;
    WL_DEVICE->settings.shortPreamble = enabled;
    if (!enabled)
        link->capability = link->capability & ~0x20;
    else
        link->capability = link->capability | 0x20;
    /* The beacon capability field follows 36 bytes of headers and the 10-byte timing fields.
     * 信标能力字段位于 36 字节头部和 10 字节时间字段之后。 */
    if (link->state == WL_ACTIVE && WL_DEVICE->settings.configuredMode == 1)
        WL_DEVICE->tx.slots[6].frame[23] = link->capability;
#endif

    if (!enabled)
        WL_PREAMBLE &= ~6;
    else
        WL_PREAMBLE |= 6;
    UpdateWlRateTiming();
    return 0;
}

int SetWlAuthenticationMode(unsigned mode)
{
    if (mode > 1)
        return 5;
    WL_DEVICE->settings.authMode = mode;
    return 0;
}

int SetWlClearChannelAssessment(u16 mode, u16 threshold)
{
    if (mode > 3)
        return 5;
    if (threshold > 63)
        return 5;
    WriteWlBaseband(0x13, mode);
    WriteWlBaseband(0x35, threshold);
    return 0;
}
