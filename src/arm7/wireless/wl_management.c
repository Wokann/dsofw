#include "wl_alarm.h"
#include "wl_registers.h"

#define WL_RF_PINS WL_REGISTER(0x19c)
#define WL_RF_STATUS WL_REGISTER(0x214)

void ChangeWlPeerState(unsigned index, unsigned state);
void WriteWlByte(u8 *dst, u8 value);
u8 ReadWlByte(const u8 *address);
void CopyWlGameInfo(const u16 *src, void *dst, u32 size);

int SetWlGameInfo(unsigned length, const u16 *data)
{
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    #define GAME_LINK (WL_DEVICE->link)
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    struct WlLink *link = &WL_DEVICE->link;
#define GAME_LINK (*link)
#endif
    const u8 *src = (const u8 *)data;
    u8 *dst;
    u32 i;

    if (length > 128)
        return 4;
    if (length) {
        /* The odd layout starts with a padding byte. / 奇地址布局先写一字节填充。 */
        if (GAME_LINK.gameInfoFlags & 1) {
            dst = GAME_LINK.gameInfo;
            WriteWlByte(dst, 0xff);
            dst++;
            for (i = 0; i < length; i++) {
                WriteWlByte(dst, ReadWlByte(src));
                dst++;
                src++;
            }
        } else {
            CopyWlGameInfo(data, GAME_LINK.gameInfo, length + 1);
        }
    }
    GAME_LINK.gameInfoSize = length;
    GAME_LINK.gameInfoChanged = 1;
    return 0;
#undef GAME_LINK
}

void SetWlAssociationId(u16 id)
{
    WL_DEVICE->link.associationId = id;
    WL_DEVICE->tx.associationMask = 1u << id;
    WL_AID_FULL = id;
    WL_AID_LOW = id;
}

#if FW_REGION == INTL && FW_INTL_VERSION < 3
void ClearWlAssociationId(void)
{
    WL_DEVICE->link.associationId = 0;
    WL_DEVICE->tx.associationMask = 0;
    /* Wait until the radio stops using the current ID. / 等待射频状态允许清除关联 ID。 */
    while ((WL_RF_PINS & 1) || WL_RF_STATUS == 6 || WL_RF_STATUS == 5) {}
    WL_AID_LOW = 0;
    WL_AID_FULL = 0;
    if (WL_DEVICE->link.parentPeer) {
        CancelWlPeerTx(WL_DEVICE->link.parentPeer);
        ChangeWlPeerState(WL_DEVICE->link.parentPeer, WL_READY);
        WL_DEVICE->link.parentPeer = 0;
    }
}
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
void WaitForWlRfIdle(void);

void ClearWlAssociationId(void)
{
    struct WlLink *link = &WL_DEVICE->link;

    link->associationId = 0;
    WL_DEVICE->tx.associationMask = 0;
    WaitForWlRfIdle();
    WL_AID_LOW = 0;
    WL_AID_FULL = 0;
    if (link->parentPeer) {
        CancelWlPeerTx(link->parentPeer);
        ChangeWlPeerState(link->parentPeer, WL_READY);
        link->parentPeer = 0;
    }
}
#endif
