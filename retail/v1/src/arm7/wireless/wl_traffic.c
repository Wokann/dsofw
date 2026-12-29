#include "wl_service_calls.h"
#include "wl_device.h"

#define BEACON_BODY ((u8 *)0x04804258)

u8 ReadWlByte(const u8 *address);
void WriteWlByte(u8 *address, u8 value);

void SetWlTrafficBit(unsigned index)
{
    u8 *tim = BEACON_BODY + WL_DEVICE->link.timOffset;
    u32 mask = DisableWlIrqs(WL_QUEUE_IRQ);

    /* Bit 0 of bitmap control marks group traffic. / 位图控制字段的最低位标记组播待发。 */
    if (!index) {
        unsigned value = ReadWlByte(tim + 4) | 1;
        WriteWlByte(tim + 4, value);
    } else {
        unsigned id = WL_DEVICE->settings.peers[index].associationId;
        u8 *entry = tim + 5 + (id >> 3);

        unsigned value = ReadWlByte(entry) | (1 << (id & 7));
        WriteWlByte(entry, value);
    }
    EnableWlIrqs(mask);
}

void ClearWlTrafficBit(unsigned index)
{
    u8 *tim = BEACON_BODY + WL_DEVICE->link.timOffset;
    u32 mask = DisableWlIrqs(WL_QUEUE_IRQ);

    /* Bit 0 of bitmap control marks group traffic. / 位图控制字段的最低位标记组播待发。 */
    if (!index) {
        unsigned value = ReadWlByte(tim + 4) & 0xfe;
        WriteWlByte(tim + 4, value);
    } else {
        unsigned id = WL_DEVICE->settings.peers[index].associationId;
        u8 *entry = tim + 5 + (id >> 3);

        unsigned value = ReadWlByte(entry) & ~(1 << (id & 7));
        WriteWlByte(entry, value);
    }
    EnableWlIrqs(mask);
}
