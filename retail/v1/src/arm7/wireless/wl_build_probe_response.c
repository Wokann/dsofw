#include "wl_service_calls.h"
#include "wl_frame.h"

void CopyProbeResponseHeader(const void *src, void *dst, u32 bytes);

struct WlTxFrame *BuildWlProbeResponse(const u16 *address)
{
    #define TX_LINK (WL_DEVICE->link)
    struct WlTxFrame *frame;
    unsigned n;
    struct DriverMessage *message = AllocWlMessage(&WL_DEVICE->buffers.events, 120 + TX_LINK.gameInfoSize);

    if (!message) {
        FlagWlError(2);
        return (struct WlTxFrame *)message;
    }
    message->operation = 0xffff;
    frame = (struct WlTxFrame *)message->data;
    CopyProbeResponseHeader(&WL_DEVICE->txTemplate, &frame->header, sizeof(frame->header));
    frame->body.probe.interval = TX_LINK.beaconInterval;
    frame->body.probe.capability = TX_LINK.capability;
    n = AppendWlSsid((u8 *)(&frame->body.probe + 1));
    n += AppendWlRates((u8 *)(&frame->body.probe + 1) + n);
    n += AppendWlChannel((u8 *)(&frame->body.probe + 1) + n);
    n += AppendWlVendor((u8 *)(&frame->body.probe + 1) + n);
    frame->header.bodyLength = 12 + n;
    frame->header.length = frame->header.bodyLength + WL_MAC_OVERHEAD;
    frame->header.control = 0x50;
    CopyWlAddress(frame->header.destination, address);
    return frame;
#undef TX_LINK
}
