#include "wl_elements.h"

u8 ReadWlByte(const u8 *address);
void WriteWlByte(u8 *address, u8 value);
void FillWlBeaconEntry(u16 value, void *dst, unsigned size);

void RecordWlBeacon(unsigned channel, const struct WlBeaconFrame *beacon, const u8 *ssid)
{
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    struct WlBeaconEntry *entry = WL_DEVICE->beacons;
    unsigned i, freeSlot, oldest, shortest;
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    unsigned i, freeSlot, oldest, shortest;
    struct WlBeaconEntry *entry = WL_DEVICE->beacons;
#endif

    if (ReadWlByte(ssid + 1) > 32)
        return;
    /* Prefer a matching BSSID, then the last empty slot, then the shortest lifetime.
     * 优先更新同一 BSSID，否则选最后一个空位，再考虑剩余时间最短的记录。 */
    freeSlot = 4;
    oldest = 4;
    shortest = 0x400;
    for (i = 0; i < 4; i++, entry++) {
        if (entry->signal) {
        #if FW_REGION == INTL && FW_INTL_VERSION < 3
            if (entry->bssid[2] == beacon->frame.rx.mac.addr3[2]
                && entry->bssid[1] == beacon->frame.rx.mac.addr3[1]
                && entry->bssid[0] == beacon->frame.rx.mac.addr3[0])
        #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
            if (WlAddressesEqual(entry->bssid, beacon->frame.rx.mac.addr3))
        #endif
                goto selected;
            if (entry->lifetime < shortest) {
                shortest = entry->lifetime;
                oldest = i;
            }
        } else {
            freeSlot = i;
        }
    }
    if (freeSlot != 4)
        i = freeSlot;
    else if (oldest != 4)
        i = oldest;
    else
        return;

selected:
    entry = &WL_DEVICE->beacons[i];
    {
        volatile u16 zero = 0;
        FillWlBeaconEntry(zero, entry, sizeof(*entry));
    }
    entry->lifetime = 0x400;
    entry->signal = beacon->frame.rx.signal & 0xff;
    entry->channel = channel;
    CopyWlAddress(entry->bssid, beacon->frame.rx.mac.addr3);
    entry->ssidLength = ReadWlByte(ssid + 1);
    i = 0;
    ssid += 2;
    for (; i < entry->ssidLength; i++)
        WriteWlByte(&entry->ssid[i], ReadWlByte(ssid + i));
    entry->interval = beacon->info.interval;
    entry->capability = beacon->info.capability;
}
