#include "wl_device.h"

void ClearWlSettings(u16 value, void *dst, u32 bytes);
void ClearWlLink(u16 value, void *dst, u32 bytes);

void InitWlLink(struct WlPeer *peers, unsigned count)
{
    /* Preserve the game info buffer across both clears.
     * 两次清零都不改变游戏信息缓冲区的地址。 */
    u8 *info = WL_DEVICE->link.gameInfo;
    volatile u16 zero = 0;
    ClearWlSettings(zero, &WL_DEVICE->settings, sizeof(WL_DEVICE->settings));
    {
        volatile u16 zero = 0;
        ClearWlLink(zero, &WL_DEVICE->link, sizeof(WL_DEVICE->link));
    }
    WL_DEVICE->settings.peers = peers;
    WL_DEVICE->settings.peerCapacity = count;
    WL_DEVICE->settings.peerLimit = count;
    WL_DEVICE->link.gameInfo = info;
}
