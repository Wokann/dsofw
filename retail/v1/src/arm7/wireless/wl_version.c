#include "wl_device.h"
#include "wl_registers.h"

#define WL_ID (*(volatile u16 *)0x04808000)

extern const char EmbeddedVersionText[];
void CopyWlVersion(const void *src, void *dst, u32 size);

int WlReadVersion(struct DriverMessage *request, struct DriverReply *reply)
{
    reply->words = 9;
    CopyWlVersion(EmbeddedVersionText, reply->data, 8);
    reply->data[4] = WL_ID;
    reply->data[5] = ReadWlBaseband(0);
    reply->data[6] = CalculateWlConfigCrc();
    reply->data[7] = WL_DEVICE->radio.params.type;
    return 0;
}
