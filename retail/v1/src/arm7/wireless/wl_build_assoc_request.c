#include "wl_service_calls.h"
#include "wl_frame.h"

void CopyAssociationRequestHeader(const void *src, void *dst, u32 bytes);

struct WlTxFrame *BuildWlAssociationRequest(const u16 *address)
{
    #define TX_LINK (WL_DEVICE->link)
    struct WlTxFrame *frame;
    unsigned n;
    struct DriverMessage *message = AllocWlMessage(&WL_DEVICE->buffers.events, 94);

    if (!message) {
        FlagWlError(2);
        return (struct WlTxFrame *)message;
    }
    message->operation = 0xffff;
    frame = (struct WlTxFrame *)message->data;
    CopyAssociationRequestHeader(&WL_DEVICE->txTemplate, &frame->header, sizeof(frame->header));
    frame->body.request.capability = TX_LINK.capability;
    frame->body.request.interval = TX_LINK.listenInterval;
    n = AppendWlSsid((u8 *)(&frame->body.request + 1));
    n += AppendWlRates((u8 *)(&frame->body.request + 1) + n);
    frame->header.bodyLength = 4 + n;
    frame->header.length = frame->header.bodyLength + WL_MAC_OVERHEAD;
    frame->header.control = 0;
    CopyWlAddress(frame->header.destination, address);
    return frame;
#undef TX_LINK
}
