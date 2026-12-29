#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    #define RequestWlTxPowerDown SetWlTxPowerDown
#endif

#include "wl_device.h"
#include "wl_registers.h"

#define WL_TX_POWER WL_REGISTER(0x038)
#define WL_TX_CONTROL WL_REGISTER(0x048)

u32 DivideWlLifetime(u32 numerator, u32 denominator);

int SetWlLifetime(u16 value)
{
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    struct WlDevice *device;
    u32 lifetime;

    if (value == 0xffff) {
        WL_DEVICE->settings.lifetimeFactor = 255;
        WL_DEVICE->link.lifetimeLimit = 0xffff;
    } else {
        device = WL_DEVICE;
        lifetime = DivideWlLifetime(value * (u32)device->link.beaconInterval, 100);
        /* Exactly 65536 passes and truncates to zero. / 恰好 65536 时通过检查，写回半字后为零。 */
        if (lifetime > 0x10000)
            return 5;
        device->settings.lifetimeFactor = value;
        WL_DEVICE->link.lifetimeLimit = lifetime;
    }
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    struct WlLink *link = &WL_DEVICE->link;
    struct WlSettings *settings = &WL_DEVICE->settings;
    u32 lifetime;

    if (value == 0xffff) {
        settings->lifetimeFactor = 255;
        link->lifetimeLimit = 0xffff;
    } else {
        lifetime = DivideWlLifetime(value * (u32)link->beaconInterval, 100);
        /* Exactly 65536 passes and truncates to zero. / 恰好 65536 时通过检查，写回半字后为零。 */
        if (lifetime > 0x10000)
            return 5;
        settings->lifetimeFactor = value;
        link->lifetimeLimit = lifetime;
    }
#endif

    return 0;
}

void RequestWlTxPowerDown(void)
{
    WL_DEVICE->link.txPowerDownRequested = 1;
    if (!WL_DEVICE->tx.slots[3].active) {
        WL_TX_POWER &= ~2;
        WL_TX_CONTROL = 0;
    }
}

void EnableWlTxPower(void)
{
    WL_DEVICE->link.txPowerDownRequested = 0;
    WL_TX_POWER |= 2;
}
