#include "wl_service_calls.h"
#include "wl_elements.h"

u8 ReadWlByte(const u8 *address);
void WriteWlByte(u8 *address, u8 value);
int DivideWlEventLength(int value, int divisor);
void CopyWlEventData(const u8 *src, u8 *dst, unsigned size);

int ReportWlBeacon(struct WlRxFrame *frame)
{
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    #define BEACON_LINK (WL_DEVICE->link)
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    struct WlLink *link = &WL_DEVICE->link;
#define BEACON_LINK (*link)
#endif
    struct DriverBeaconEvent *event = (void *)AllocWlMessage(&WL_DEVICE->buffers.events,
                                                             WL_DEVICE->link.gameInfoSize + sizeof(*event) + 2);

    if (!event) {
        FlagWlError(1);
        return 0;
    }
    event->message.operation = 0x8d;
    event->message.words = 22 + DivideWlEventLength(BEACON_LINK.gameInfoSize + 1, 2);
    WriteWlByte(&event->signal, frame->rx.signal);
    WriteWlByte(&event->info, frame->rx.info);
    CopyWlAddress(event->address, frame->rx.mac.addr2);
    event->gameInfoSize = BEACON_LINK.gameInfoSize;
    if (event->gameInfoSize) {
        /* Skip the extra leading byte saved for an odd vendor element.
         * 厂商元素从奇地址开始时，跳过接收端额外保存的首字节。 */
        if (BEACON_LINK.gameInfoFlags & 1) {
            const u8 *src = BEACON_LINK.gameInfo + 1;
            u8 *dst = event->gameInfo;
            unsigned i;

            for (i = 0; i < event->gameInfoSize; i++) {
                WriteWlByte(dst, ReadWlByte(src));
                src++;
                dst++;
            }
        } else {
            CopyWlEventData(BEACON_LINK.gameInfo, event->gameInfo, event->gameInfoSize + 1);
        }
    }
    SendWlReply(&WL_DEVICE->buffers.events, &event->message);
    return 1;
#undef BEACON_LINK
}
