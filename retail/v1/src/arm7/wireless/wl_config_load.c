#include "wl_service_calls.h"
#include "wl_device.h"

void WlLockSpi(u32 id);
void WlUnlockSpi(u32 id);
void WlReadFlash(u32 offset, u32 size, u8 *dst);
void WaitWlFlash(void);

int LoadWlConfig(void)
{
    unsigned length;

    WlLockSpi(WL_DEVICE->spiLock);
    WaitWlFlash();
    length = 0;
    WlReadFlash(WL_CONFIG_OFFSET + sizeof(u16), sizeof(u16), (u8 *)&length);
    WlUnlockSpi(WL_DEVICE->spiLock);
    if (length < WL_CONFIG_MIN || length > WL_CONFIG_MAX)
        return 0;
    /* The stored length includes itself and excludes the preceding CRC.
     * 长度包含长度字段本身，前面的 CRC 另占两个字节。 */
    length += sizeof(u16);
    WL_DEVICE->config = (struct WlConfig *)AllocWlMessage(&WL_DEVICE->buffers.events, length);
    if (!WL_DEVICE->config)
        return 0;
    WL_DEVICE->config = (struct WlConfig *)&((struct DriverMessage *)WL_DEVICE->config)->operation;
    WlLockSpi(WL_DEVICE->spiLock);
    WaitWlFlash();
    WlReadFlash(WL_CONFIG_OFFSET, length, (u8 *)WL_DEVICE->config);
    WlUnlockSpi(WL_DEVICE->spiLock);
    return 1;
}

#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    /* Read directly from flash while holding the SPI lock.
     * 持有 SPI 锁时直接读取闪存。 */
#endif
