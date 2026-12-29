#include "wl_frame.h"

extern const u16 WlRates[16];
void CopyWlAddressPair(u16 *dst, const u16 *first, const u16 *second);

void BuildWlPsPoll(u16 associationId)
{
    volatile u16 *frame = WL_DEVICE->tx.slots[2].frame;

    /* A PS-Poll uses the association ID in the duration field.
     * 省电轮询帧在时长字段中携带关联 ID。 */
    frame[0] = 0;
    frame[1] = 0;
    frame[2] = 0;
    frame[5] = 20;
    frame[6] = 0xa4;
    frame[7] = 0xc000 | associationId;
    CopyWlAddressPair((u16 *)(frame + 8), WL_DEVICE->link.bssid, WL_DEVICE->settings.address);
}
