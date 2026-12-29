#include "wl_service_calls.h"
#include "wl_frame.h"

#if FW_REGION == INTL && FW_INTL_VERSION < 3
    void CopyProbeResponseHeader(const void *src, void *dst, u32 bytes);
#endif

struct WlTxFrame *BuildWlProbeResponse(const u16 *address)
{
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    #define TX_LINK (WL_DEVICE->link)
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    struct WlLink *link = &WL_DEVICE->link;
#define TX_LINK (*link)
#endif
    struct WlTxFrame *frame;
    unsigned n;
    struct DriverMessage *message = AllocWlMessage(&WL_DEVICE->buffers.events, 120 + TX_LINK.gameInfoSize);

    if (!message) {
        FlagWlError(2);
        return (struct WlTxFrame *)message;
    }
    message->operation = 0xffff;
    frame = (struct WlTxFrame *)message->data;
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    CopyProbeResponseHeader(&WL_DEVICE->txTemplate, &frame->header, sizeof(frame->header));
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    InitWlTxHeader(&frame->header, address);
#endif
    frame->body.probe.interval = TX_LINK.beaconInterval;
    frame->body.probe.capability = TX_LINK.capability;
    n = AppendWlSsid((u8 *)(&frame->body.probe + 1));
    n += AppendWlRates((u8 *)(&frame->body.probe + 1) + n);
    n += AppendWlChannel((u8 *)(&frame->body.probe + 1) + n);
    n += AppendWlVendor((u8 *)(&frame->body.probe + 1) + n);
    frame->header.bodyLength = 12 + n;
    frame->header.length = frame->header.bodyLength + WL_MAC_OVERHEAD;
    frame->header.control = 0x50;
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    CopyWlAddress(frame->header.destination, address);
#endif
    return frame;
#undef TX_LINK
}
