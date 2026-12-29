#include "wl_options.h"
#include "wl_registers.h"

#define WL_MODE_WEP WL_REGISTER(0x006)
#define WL_RETRY_LIMIT WL_REGISTER(0x02c)
#define WL_KEY_SLOT(i) ((volatile u16 *)(0x04805f80 + 32 * (i)))

void CopyWlAddress(u16 *dst, const u16 *src);
int SetWlPowerSave(unsigned enabled);
void UpdateWlRateTiming(void);
void WriteWlTxData(volatile u16 *dst, const u16 *src, u32 bytes);

int SetWlMacAddress(const u16 *address)
{
    if (*address & 1)
        return 5;
    CopyWlAddress(WL_DEVICE->settings.address, address);
    CopyWlAddress((u16 *)&WL_REGISTER(0x018), address);
    WL_DEVICE->settings.configuredFields |= 2;
    return 0;
}

int SetWlRetryLimit(u16 limit)
{
    if (limit > 255)
        return 5;
    WL_DEVICE->settings.retryLimit = limit;
    WL_RETRY_LIMIT = limit;
    return 0;
}

int SetWlEnabledChannels(u16 mask)
{
    if (!(mask & 0x7ffe))
        return 5;
    WL_DEVICE->settings.enabledChannels = mask;
    WL_DEVICE->settings.configuredFields |= 4;
    return 0;
}

int SetWlMode(u16 mode)
{
    if (mode > 3)
        return 5;
    WL_DEVICE->settings.configuredMode = mode;
    WL_DEVICE->link.mode = mode;
    WL_MODE_WEP = (WL_MODE_WEP & 0xfff8) | mode;
    SetWlPowerSave(WL_DEVICE->link.powerSave);
    WL_DEVICE->settings.configuredFields |= 8;
    return 0;
}

int SetWlRateMode(unsigned mode)
{
    if (mode <= 2) {
        WL_DEVICE->settings.rateMode = mode;
        UpdateWlRateTiming();
        return 0;
    }
    return 5;
}

int SetWlPrivacyMode(unsigned mode)
{
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    if (mode > 3)
        return 5;
    WL_DEVICE->settings.privacyMode = mode;
    if (mode == 0) {
        WL_DEVICE->link.capability &= ~0x10;
        WL_DEVICE->link.frameControl &= ~0x4000;
    } else {
        WL_DEVICE->link.capability |= 0x10;
        WL_DEVICE->link.frameControl |= 0x4000;
    }
    if (WL_DEVICE->link.state == WL_ACTIVE && WL_DEVICE->settings.configuredMode == 1)
        WL_DEVICE->tx.slots[6].frame[23] = WL_DEVICE->link.capability;
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    struct WlLink *link = &WL_DEVICE->link;

    if (mode > 3)
        return 5;
    WL_DEVICE->settings.privacyMode = mode;
    if (mode == 0) {
        link->capability = link->capability & ~0x10;
        link->frameControl = link->frameControl & ~0x4000;
    } else {
        link->capability = link->capability | 0x10;
        link->frameControl = link->frameControl | 0x4000;
    }
    if (link->state == WL_ACTIVE && mode == 1)
        WL_DEVICE->tx.slots[6].frame[23] = link->capability;
#endif

    /* Software mode 0 still programs 1 in the hardware field.
     * 软件模式为 0 时，寄存器对应字段仍写入 1。 */
    if (mode == 0)
        mode = 1;
    WL_MODE_WEP = (WL_MODE_WEP & 0xffc7) | (mode << 3);
    return 0;
}

int SetWlKeyIndex(unsigned index)
{
    if (index > 3)
        return 5;
    WL_DEVICE->settings.keyIndex = index;
    return 0;
}

int LoadWlKeys(const u16 keys[4][10])
{
    WriteWlTxData(WL_KEY_SLOT(0), keys[0], sizeof(keys[0]));
    WriteWlTxData(WL_KEY_SLOT(1), keys[1], sizeof(keys[1]));
    WriteWlTxData(WL_KEY_SLOT(2), keys[2], sizeof(keys[2]));
    WriteWlTxData(WL_KEY_SLOT(3), keys[3], sizeof(keys[3]));
    return 0;
}

int SetWlOmitBeaconSsid(u16 enabled)
{
    if (enabled > 1)
        return 5;
    WL_DEVICE->settings.omitBeaconSsid = enabled;
    return 0;
}

int SetWlRequireProbeSsid(u16 enabled)
{
    if (enabled > 1)
        return 5;
    WL_DEVICE->settings.requireProbeSsid = enabled;
    return 0;
}
