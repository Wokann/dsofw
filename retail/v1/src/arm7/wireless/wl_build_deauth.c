#include "wl_service_calls.h"
#include "wl_frame.h"

void CopyDeauthenticationHeader(const void *src, void *dst, u32 bytes);

struct WlTxFrame *BuildWlDeauthentication(const u16 *address, u16 reason)
{
    struct WlTxFrame *frame;
    struct DriverMessage *message = AllocWlMessage(&WL_DEVICE->buffers.events, 54);

    if (!message) {
        FlagWlError(2);
        return (struct WlTxFrame *)message;
    }
    message->operation = 0xffff;
    frame = (struct WlTxFrame *)message->data;
    CopyDeauthenticationHeader(&WL_DEVICE->txTemplate, &frame->header, sizeof(frame->header));
    frame->body.reason = reason;
    frame->header.bodyLength = 2;
    frame->header.length = frame->header.bodyLength + WL_MAC_OVERHEAD;
    frame->header.control = 0xc0;
    CopyWlAddress(frame->header.destination, address);
    return frame;
}
