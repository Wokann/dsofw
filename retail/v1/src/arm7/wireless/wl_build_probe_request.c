#include "wl_service_calls.h"
#include "wl_frame.h"

void CopyProbeRequestHeader(const void *src, void *dst, u32 bytes);

struct WlTxFrame *BuildWlProbeRequest(const u16 *address)
{
    struct WlTxFrame *frame;
    unsigned n;
    struct DriverMessage *message = AllocWlMessage(&WL_DEVICE->buffers.events, 90);

    if (!message) {
        FlagWlError(2);
        return (struct WlTxFrame *)message;
    }
    message->operation = 0xffff;
    frame = (struct WlTxFrame *)message->data;
    CopyProbeRequestHeader(&WL_DEVICE->txTemplate, &frame->header, sizeof(frame->header));
    n = AppendWlSsid((u8 *)&frame->body);
    n += AppendWlRates((u8 *)&frame->body + n);
    frame->header.bodyLength = n;
    frame->header.length = n + WL_MAC_OVERHEAD;
    frame->header.control = 0x40;
    CopyWlAddress(frame->header.destination, address);
    return frame;
}
