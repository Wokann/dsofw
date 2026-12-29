#include "wl_device.h"

void WlLockSpi(u32 id);
void WlUnlockSpi(u32 id);
void WlReadFlash(u32 offset, u32 size, u8 *dst);
void WaitWlFlash(void);

#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
/* Read directly from flash while holding the SPI lock.
 * 持有 SPI 锁时直接读取闪存。 */
void ReadWlFlashRange(unsigned offset, unsigned size, u8 *dst)
{
    WlLockSpi(WL_DEVICE->spiLock);
    WaitWlFlash();
    WlReadFlash(offset, size, dst);
    WlUnlockSpi(WL_DEVICE->spiLock);
}
#endif
