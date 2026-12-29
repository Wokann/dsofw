#include "wl_service_calls.h"
#include "wl_device.h"

#if FW_REGION == INTL && FW_INTL_VERSION < 3
    #define BEACON_BODY ((u8 *)0x04804258)
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    #define BEACON_BODY ((u8 *)0x0480425c)
#endif

u8 ReadWlByte(const u8 *address);
void WriteWlByte(u8 *address, u8 value);

void SetWlTrafficBit(unsigned index)
{
#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    if (GetWlPeerState(index) != WL_ACTIVE)
        return;
#endif
    u8 *tim = BEACON_BODY + WL_DEVICE->link.timOffset;
    u32 mask = DisableWlIrqs(WL_QUEUE_IRQ);

    /* Bit 0 of bitmap control marks group traffic. / 位图控制字段的最低位标记组播待发。 */
    if (!index) {
        unsigned value = ReadWlByte(tim + 4) | 1;
        WriteWlByte(tim + 4, value);
    } else {
    #if FW_REGION == INTL && FW_INTL_VERSION < 3
        unsigned id = WL_DEVICE->settings.peers[index].associationId;
    #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
        unsigned id = GetWlPeerAssociationId(index);
    #endif
        u8 *entry = tim + 5 + (id >> 3);

        unsigned value = ReadWlByte(entry) | (1 << (id & 7));
        WriteWlByte(entry, value);
    }
    EnableWlIrqs(mask);
}

void ClearWlTrafficBit(unsigned index)
{
#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    if (GetWlPeerState(index) != WL_ACTIVE)
        return;
#endif
    u8 *tim = BEACON_BODY + WL_DEVICE->link.timOffset;
    u32 mask = DisableWlIrqs(WL_QUEUE_IRQ);

    /* Bit 0 of bitmap control marks group traffic. / 位图控制字段的最低位标记组播待发。 */
    if (!index) {
        unsigned value = ReadWlByte(tim + 4) & 0xfe;
        WriteWlByte(tim + 4, value);
    } else {
    #if FW_REGION == INTL && FW_INTL_VERSION < 3
        unsigned id = WL_DEVICE->settings.peers[index].associationId;
    #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
        unsigned id = GetWlPeerAssociationId(index);
    #endif
        u8 *entry = tim + 5 + (id >> 3);

        unsigned value = ReadWlByte(entry) & ~(1 << (id & 7));
        WriteWlByte(entry, value);
    }
    EnableWlIrqs(mask);
}
